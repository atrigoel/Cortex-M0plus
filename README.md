# Cortex-M0plus
## PyOCD

PyOCD is a Python library for programming and debugging ARM Cortex-M microcontrollers using CMSIS-DAP compatible debug probes. It supports various Cortex-M cores, including Cortex-M0+, and provides a convenient interface for flashing firmware, setting breakpoints, and inspecting memory and registers.

## Features
- Flash programming
- Breakpoint management
- Memory and register inspection
- Support for multiple Cortex-M cores
- CMSIS-DAP compatible debug probes
- Integration with Python scripts for automation

## Installation

You can install PyOCD using pip:

```bash
pip install pyocd
``` 
### Install packages
```bash
pyocd pack update
pyocd pack install <package_name>
```
## Usage

After installing PyOCD, you can use it to interact with your Cortex-M microcontroller. For example, to list connected debug probes:

```bash
pyocd list
```
To query available targets:

```bash
pyocd list --targets
```

To find if device is supported:

```bash
pyocd list --targets | grep -i <device_name>
```

To flash a firmware file to your microcontroller:

```bash
pyocd flash <firmware_file>
```
## Additional Commands

PyOCD provides several other useful commands for debugging and interacting with your microcontroller:

- `pyocd gdbserver` : Start a GDB server for remote debugging.
- `pyocd reset` : Reset the target microcontroller.
- `pyocd erase` : Erase the flash memory of the target microcontroller.
- `pyocd info` : Display information about the connected target.

For a full list of commands and options, refer to the [PyOCD documentation](https://pyocd.io/docs/).
