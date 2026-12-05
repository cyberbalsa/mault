// Drive UART0 and GPIO of the production ELF in simavr, single-stepping
// virtual time from stdin. Firmware replies and fixture observations use
// separate line prefixes so mid-command steps preserve partial UART lines.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sim_avr.h>
#include <sim_elf.h>
#include <avr_uart.h>
#include <avr_ioport.h>

static avr_t *cpu;
static avr_irq_t *rx;
static void advance(unsigned us) {
    avr_cycle_count_t end = cpu->cycle + (avr_cycle_count_t)us * 16;
    while (cpu->cycle < end) {
        int state = avr_run(cpu);
        if (state == cpu_Crashed || state == cpu_Done) exit(2);
    }
}
static void uart_out(avr_irq_t *irq, uint32_t value, void *param) {
    static char buf[2048];
    static size_t used;
    if (value == '\n') {
        buf[used] = 0;
        printf("UART %s\n", buf);
        used = 0;
    } else if (value != '\r') {
        if (used == sizeof(buf) - 1) exit(3);
        buf[used++] = value;
    }
}
struct pulse { avr_cycle_count_t rise; unsigned width, edges; };
static struct pulse traces[4];
static void edge(avr_irq_t *irq, uint32_t value, void *param) {
    struct pulse *p = param;
    if (value & 1) {
        p->rise = cpu->cycle;
        ++p->edges;
    } else if (p->edges) {
        p->width = (cpu->cycle - p->rise) / 16;
    }
}
int main(int argc, char **argv) {
    elf_firmware_t fw = {0};
    if (argc != 2 || elf_read_firmware(argv[1], &fw) < 0) return 1;
    cpu = avr_make_mcu_by_name("atmega2560");
    if (!cpu || avr_init(cpu)) return 1;
    avr_load_firmware(cpu, &fw);
    cpu->frequency = 16000000;
    uint32_t flags = 0;
    avr_ioctl(cpu, AVR_IOCTL_UART_SET_FLAGS('0'), &flags);
    rx = avr_io_getirq(cpu, AVR_IOCTL_UART_GETIRQ('0'), UART_IRQ_INPUT);
    avr_irq_register_notify(avr_io_getirq(cpu, AVR_IOCTL_UART_GETIRQ('0'), UART_IRQ_OUTPUT), uart_out, NULL);
    avr_irq_register_notify(avr_io_getirq(cpu, AVR_IOCTL_IOPORT_GETIRQ('A'), 0), edge, &traces[0]); // D22
    avr_irq_register_notify(avr_io_getirq(cpu, AVR_IOCTL_IOPORT_GETIRQ('C'), 5), edge, &traces[1]); // D32
    avr_irq_register_notify(avr_io_getirq(cpu, AVR_IOCTL_IOPORT_GETIRQ('D'), 3), edge, &traces[2]); // D18
    avr_irq_register_notify(avr_io_getirq(cpu, AVR_IOCTL_IOPORT_GETIRQ('C'), 4), edge, &traces[3]); // D33
    avr_ioport_external_t external[26] = {0};
    char line[1024];
    while (fgets(line, sizeof(line), stdin)) {
        unsigned ms, bit, level;
        char port;
        if (!strncmp(line, "send ", 5)) {
            for (const char *p = line + 5; *p; ++p) {
                avr_raise_irq(rx, (unsigned char)*p);
                advance(1200);
            }
        } else if (sscanf(line, "wait %u", &ms) == 1) {
            advance(ms * 1000);
        } else if (sscanf(line, "pin %c %u %u", &port, &bit, &level) == 3) {
            if (port < 'A' || port > 'Z' || bit > 7 || level > 1) return 4;
            avr_ioport_external_t *pins = &external[port - 'A'];
            pins->name = port;
            pins->mask |= 1U << bit;
            pins->value = (pins->value & ~(1U << bit)) | (level << bit);
            avr_ioctl(cpu, AVR_IOCTL_IOPORT_SET_EXTERNAL(port), pins);
            avr_raise_irq(avr_io_getirq(cpu, AVR_IOCTL_IOPORT_GETIRQ(port), bit), level);
        } else if (!strncmp(line, "expansion", 9)) {
            printf("PULSES %u %u %u %u\n", traces[2].edges, traces[2].width, traces[3].edges, traces[3].width);
        } else if (!strncmp(line, "trace", 5)) {
            printf("PULSES %u %u %u %u\n", traces[0].edges, traces[0].width, traces[1].edges, traces[1].width);
        } else if (!strncmp(line, "reset", 5)) {
            avr_reset(cpu);
        } else return 4;
        puts("DONE");
        fflush(stdout);
    }
    avr_terminate(cpu);
}
