# Multiple UART Logging Backends

Runtime switching between UART logging backends on nRF54L15-DK. For NCS V3.1.1

Based on Zephyr's `tests/subsys/logging/log_backend_uart/` test with `multi.overlay`.

## How it works

1. **Device tree**: Define `zephyr,log-uart` chosen node with multiple UARTs:
   ```dts
   chosen {
       zephyr,console = &uart20;      /* Required - LOG_BACKEND_UART depends on UART_CONSOLE */
       zephyr,log-uart = &log_uarts;
   };

   log_uarts: log_uarts {
       compatible = "zephyr,log-uart";
       uarts = <&uart20 &uart30>;     /* Creates log_backend_uart0, log_backend_uart1 */
   };
   ```

2. **Runtime control**: Use `log_backend_enable()`/`log_backend_disable()` to switch backends.

3. **Backend names**: With `zephyr,log-uart`, backends are named `log_backend_uart0`, `log_backend_uart1`, etc.

## Pin mapping (nRF54L15-DK)

| UART   | TX    | RX    |
|--------|-------|-------|
| uart20 | P1.04 | P1.05 |
| uart30 | P0.00 | P0.01 |

## Usage

- Button 0: Switch logging to uart20
- Button 1: Switch logging to uart30

## Build & Flash

```bash
source /opt/ncs/sdks/ncs-v3.1.1/activate-nrf.sh
west build -b nrf54l15dk/nrf54l15/cpuapp
west flash
```

## Key Kconfig note

`CONFIG_LOG_BACKEND_UART` depends on `CONFIG_UART_CONSOLE`, so `zephyr,console` must remain defined.
