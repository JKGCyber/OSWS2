global enable_hardware_interrupts
enable_hardware_interrupts:
    sti                     ; turn interrupts on
    ret

global disable_hardware_interrupts
disable_hardware_interrupts:
    cli                     ; turn interrupts off