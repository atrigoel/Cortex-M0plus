## Linker Script Naming

The linker script for a given device is named according to the device identifier. For example, for the device `STM32G030F6P6`, the linker script is:

```
ldscripts/STM32G030F6P6.ld
```

This naming convention allows the build system to automatically select the correct linker script based on the `DEVICE` variable in `device.mk`.
You can follow this naming convention for other devices as well, ensuring that the linker script filename matches the device identifier exactly (Case-sensitive).
This allowes for the build system to correctly identify and use the appropriate linker script for the specified device without manual intervention (different devices may differ in RAM and Flash sizes).

## Startup File Naming

The startup file for a given device is named according to the device identifier. For example, for the device `STM32G030F6P6`, the startup file is:

```
src/startup/startup_stm32g030xx.c
```

This naming convention allows the build system to automatically select the correct startup file based on the `DEVICE` variable in `device.mk`.
You can follow this naming convention for other devices as well, ensuring that the startup filename matches the device identifier exactly (Case-sensitive).
Usially the devices with same name prefix (e.g., `STM32G030`) share the same startup file, which is why the last part of the filename is replaced with `xx` to indicate it is common for all variants within that prefix.
This approach helps to reduce redundancy and ensures that all devices within the same family use a consistent startup sequence.

Note that the `xx` in the filename is a convention to indicate that the file is shared among multiple variants, and it should not be replaced with the actual device identifier.

## C++ usage
ST's `.s` calls `bl __libc_init_array` before `main`. Our C `Reset_Handler` doesn't. That call runs:

C++ global constructors
functions marked `__attribute__((constructor))`, newlib's init hooks
If the project is pure C and you use neither of those, you don't need it. If you might add C++ or rely on newlib features later, add `__libc_init_array();` just before `SystemInit()/main()`.

The `__libc_init_array` call is present in `startup_stm32g030xx.c`, commented out in two places.
Declaration, next to the other startup externs:
1. Declaration, next to the other startup externs:

`/* extern void __libc_init_array(void); */ /* newlib: C++ ctors, constructor attrs */`

2. Call in `Reset_Handler`, between `SystemInit()` and `main()`:

`__libc_init_array();`

It goes after `SystemInit()` so that any constructors run with the clocks already set up. It also comes after the `.data`/`.bss` setup, which constructors need.

When you enable it, uncomment both lines and make sure you link against newlib, for example with `--specs=nano.specs`. If you link with `-nostdlib` or `-nostartfiles`, `__libc_init_array` won't exist and the link will fail.

### When you dont use newlib
`__libc_init_array()` won't exist, because it comes from newlib, and the link will fail if you call it. You'd need to run the constructors yourself, which is straightforward. Your linker script already defines the symbols you need (STM32G030F6P6.ld lines 84–109), so only a small loop is missing.

#### Replacement for `__libc_init_array`
The compiler places a pointer to each global constructor in `.preinit_array` and `.init_array`. The linker collects those between the `__*_start` and `__*_end` symbols. You just call each pointer in order:

```c
extern void (*__preinit_array_start[])(void);
extern void (*__preinit_array_end[])(void);
extern void (*__init_array_start[])(void);
extern void (*__init_array_end[])(void);

for (void (**p)(void) = __preinit_array_start; p < __preinit_array_end; p++) {
    (*p)();
}
for (void (**p)(void) = __init_array_start; p < __init_array_end; p++) {
    (*p)();
}
```
Call `init_array()` in the same place as the commented `__libc_init_array()`, after `SystemInit()` and before `main()`. You can ignore `.fini_array` (destructors), because `main()` never returns on bare metal.

Other things C++ needs without a C library
These are compiler flags and small stub functions, not startup code:

|Need   |Fix|
|-------|---|
|Exceptions and RTTI pull in a large runtime|`-fno-exceptions -fno-rtti`|
|Function-local `static` objects call `__cxa_guard_acquire` |`-fno-threadsafe-statics`|
|Global destructors registered through `__cxa_atexit` / `__dso_handle`|`-fno-use-cxa-atexit`|
|Pure virtual functions reference `__cxa_pure_virtual` | Provide extern "C" void `__cxa_pure_virtual(void) { for(;;); }`|
|`new` / `delete`|	Avoid them, or define your own `operator new` / `delete` on top of a static pool|
|ISR handlers written in `.cpp`|  Declare them `extern "C"`, otherwise name mangling stops them overriding the weak aliases|
|C++ global constructors |Call init_array() as described above|
|newlib init hooks |Call init_array() as described above|
|__cxa_atexit |Provide a stub if destructors are not needed|
|atexit |Provide a stub if destructors are not needed|

`main` itself doesn't need `extern "C"`; C++ never mangles its name.

I haven't changed the file for this. I can add ``init_array()`` to startup_stm32g030xx.c, commented out next to the `__libc_init_array` lines, so you can uncomment whichever one fits your setup.