"""Run against the production AVR ELF, with an external UART and IR fixture."""
import json
import os
import subprocess
import unittest


class MegaProtocol(unittest.TestCase):
    def setUp(self):
        self.sim = subprocess.Popen(
            [os.environ["MEGA_SIM"], os.environ["MEGA_ELF"]],
            stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True,
        )
        self.addCleanup(self.close)
        self.boot, = self.step("wait 2500")
        self.seq = 0

    def close(self):
        self.sim.stdin.close()
        self.sim.wait(timeout=5)
        self.sim.stdout.close()

    def step(self, operation):
        self.sim.stdin.write(operation + "\n")
        self.sim.stdin.flush()
        result = []
        while True:
            line = self.sim.stdout.readline()
            self.assertTrue(line, "AVR simulator terminated")
            if line.startswith("UART "):
                result.append(json.loads(line[5:]))
            elif line.startswith("PULSES "):
                result.append(tuple(map(int, line.split()[1:])))
            elif line == "DONE\n":
                return result

    def send(self, payload):
        return self.step("send " + json.dumps(payload, separators=(",", ":")))

    def request(self, payload, ms=600):
        self.seq += 1
        lines = self.send(dict(payload, seq=self.seq)) + self.step(f"wait {ms}")
        self.assertEqual(len(lines), 1, lines)
        self.assertEqual(lines[0].pop("seq"), self.seq)
        return lines[0]

    def test_handshake_and_errors(self):
        status = self.request({"getStatus": True})
        for name, expected in dict(status="ready", board="uno_r4", ble="none",
                                   servoDriver="ok", servoDrivers=2, maxModules=10).items():
            self.assertEqual(self.boot[name], expected)
            self.assertEqual(status[name], expected)
        self.assertRegex(status["id"], r"^[0-9A-F]{6}$")
        self.assertEqual(status["id"], self.boot["id"])
        self.assertEqual(status["servoWriteFailures"], 0)
        self.assertEqual(self.request({"detectModules": True}), {"error": "module detection unsupported"})
        self.assertEqual(self.request({"channel": 32, "value": 300}), {"error": "channel must be 0 to 31"})
        self.assertEqual(self.request({"other": True}), {"error": "unknown command"})
        self.step("send " + "a" * 256)
        self.assertEqual(self.step("wait 200"), [{"error": "command too long"}])
        self.step("send {x")
        self.assertEqual(self.step("wait 200")[0]["error"], "invalid JSON")
        self.assertEqual(self.request({"getStatus": True})["status"], "ready")

    def test_gpio_and_legacy_layout(self):
        for offset in (0, 4):
            self.assertEqual(self.request({"setChannelOffset": offset}, 1200), {"status": "ok"})
            self.assertEqual(self.request({"getStatus": True})["maxModules"], (15-offset)//3 + 5)
            self.request({"channel": offset, "value": 307}, 100)
            self.request({"feederValue": 410}, 100)
            count, width, feeds, feeder_width = self.step("trace")[0]
            self.assertGreater(count, 0)
            self.assertAlmostEqual(width, 1499, delta=12)
            self.assertGreater(feeds, 0)
            self.assertAlmostEqual(feeder_width, 2002, delta=12)
            self.request({"feederStop": True})
            self.request({"channelStop": offset})
            before = self.step("trace")
            self.step("wait 150")
            self.assertEqual(self.step("trace"), before)

    def test_last_module_and_raw_spare(self):
        self.step("pin L 4 0")  # D45 is module 10 IR
        self.assertEqual(self.request({"readIR": True})["ir"], [False]*9 + [True])
        self.request({"channel": 30, "value": 301})
        self.request({"channel": 31, "value": 410}, 120)
        pushes, width, spare, spare_width = self.step("expansion")[0]
        self.assertGreater(pushes, 0)
        self.assertGreater(spare, 0)
        self.assertAlmostEqual(width, 1470, delta=12)
        self.assertAlmostEqual(spare_width, 2002, delta=12)
        self.request({"stop": True})
        before = self.step("expansion")
        self.step("wait 150")
        self.assertEqual(self.step("expansion"), before)

    def test_auxiliary_headers(self):
        for pin in (0, 1, 14, 22, 32, 33, 36, 45, 46, 70):
            self.assertEqual(self.request({"shieldPin": pin, "mode": "high"}, 100),
                             {"error": "shield pin unavailable"})
        for pin in (13, 19, 20, 21, 34, 35, 47, 53, *range(54, 70)):
            for mode, level in (("high", 1), ("low", 0), ("pullup", 1)):
                result = self.request({"shieldPin": pin, "mode": mode}, 100)
                self.assertEqual(result, {"status": "ok", "shieldPin": pin, "level": level})
        self.step("pin L 2 0")  # Twelfth sensor on D47
        self.assertEqual(self.request({"shieldPin": 47})["level"], 0)
        self.request({"shieldPin": 69, "mode": "high"})
        self.request({"stop": True})
        self.assertEqual(self.request({"shieldPin": 69, "mode": "high"}), {"error": "stopped"})
        self.step("pin K 7 0")
        self.assertEqual(self.request({"shieldPin": 69})["level"], 0)

    def test_sensor_feed_and_route(self):
        self.assertEqual(self.request({"readIR": True}), {"status": "ok", "ir": [False]*10, "hopper": False})
        self.assertEqual(self.request({"feeder": True}), {"status": "ok", "detected": False, "empty": True})
        self.step("pin L 3 0")  # D46 hopper loaded
        self.send({"seq": 98, "feeder": True})
        self.step("wait 100")
        self.step("pin C 1 0")  # D36 sees arriving card
        self.assertEqual(self.step("wait 1200"), [{"seq": 98, "status": "ok", "detected": True, "empty": False}])
        self.assertTrue(self.request({"feeder": True, "requireEmptyModuleOne": True})["moduleOneLoaded"])
        self.send({"seq": 99, "route": {"module": 2, "direction": "bottom", "requireLoaded": True}})
        self.step("wait 150")
        self.step("pin C 1 1")
        self.step("pin C 0 0")  # D37 sees card pass to module 2
        self.assertEqual(self.step("wait 2500"), [{"seq": 99, "status": "routed", "module": 2, "direction": "bottom"}])

    def test_self_test_and_blocked_sensor(self):
        self.step("pin C 0 0")
        self.assertEqual(self.request({"test": True}), {
            "error": "module 2 sensor is blocked - clear the device before testing", "module": 2})
        self.step("pin C 0 1")
        self.assertEqual(self.request({"test": True}, 34000), {"status": "test_complete"})

    def test_route_event_and_final_reply_share_sequence(self):
        self.step("pin C 1 0")
        for direction in ("left", "right"):
            lines = self.send({"seq": 27, "route": {"module": 1, "direction": direction, "feedNext": True}})
            lines += self.step("wait 4000")
            self.assertEqual(lines, [
                {"seq": 27, "event": "fed", "status": "ok", "detected": True, "empty": False},
                {"seq": 27, "status": "routed", "module": 1, "direction": direction, "fedNext": True},
            ])

    def test_stop_during_route(self):
        self.step("pin C 1 0")
        self.send({"seq": 4294967295, "route": {"module": 2, "direction": "left"}})
        self.send({"seq": 2, "getStatus": True})
        self.assertEqual(self.step("wait 150"), [{"seq": 2, "error": "busy", "reason": "another command is in progress"}])
        self.send({"seq": 3, "stop": True})
        self.assertEqual(self.step("wait 300"), [{"seq": 3, "status": "stopped"}, {"seq": 4294967295, "error": "stopped"}])
        self.assertTrue(self.request({"getStatus": True})["stopped"])
        self.assertEqual(self.request({"feederValue": 400}), {"error": "stopped"})
        self.request({"neutral": True}, 1500)
        self.assertNotIn("stopped", self.request({"getStatus": True}))

    def test_store_reset_and_reload(self):
        self.request({"setConfig": {"module": 1, "bottomOpen": 345}})
        self.assertTrue(self.request({"storeConfig": True})["written"])
        self.assertFalse(self.request({"storeConfig": True})["written"])
        self.step("reset")
        reboot, = self.step("wait 1800")
        self.assertEqual(reboot["id"], self.boot["id"])
        self.assertFalse(self.request({"getStoredConfig": True})["dirty"])
        stored = self.request({"getStoredConfig": 1})
        self.assertEqual(stored["bottomOpen"], 345)


if __name__ == "__main__":
    unittest.main(verbosity=2)
