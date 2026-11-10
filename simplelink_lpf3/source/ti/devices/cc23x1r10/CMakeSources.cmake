set(SOURCES_DRIVERLIB
    aes_gcc.s
    chipinfo.c
    ckmd.c
    cpu.c
    evtsvt.c
    gpio.c
    interrupt.c
    lrfd.c
    pmctl.c
    setup.c
    spi.c
    uart.c
    i2c.c
    udma.c
    adc.c
    lpcmp.c
    ioc.c
)

list(TRANSFORM SOURCES_DRIVERLIB PREPEND driverlib/)

set(SOURCES_RF_PATCHES
    lrf_mce_binary_ble_cs_cc23x1r10.c
    lrf_mce_binary_ble5_cc23x1r10.c
    lrf_mce_binary_common_cc23x1r10.c
    lrf_mce_binary_genfsk_cc23x1r10.c
    lrf_mce_binary_ieee_cc23x1r10.c
    lrf_pbe_binary_ble_cs_cc23x1r10.c
    lrf_pbe_binary_ble5_cc23x1r10.c
    lrf_pbe_binary_common_cc23x1r10.c
    lrf_pbe_binary_generic_cc23x1r10.c
    lrf_pbe_binary_ieee_cc23x1r10.c
    lrf_rfe_binary_ble_cs_cc23x1r10.c
    lrf_rfe_binary_ble_cs_nopll_cc23x1r10.c
    lrf_rfe_binary_ble5_cc23x1r10.c
    lrf_rfe_binary_ble5_nopll_cc23x1r10.c
    lrf_rfe_binary_coherent_pll_cc23x1r10.c
    lrf_rfe_binary_coherent_pll_nopll_cc23x1r10.c
    lrf_rfe_binary_common_cc23x1r10.c
    lrf_rfe_binary_common_nopll_cc23x1r10.c
    lrf_rfe_binary_genfsk_cc23x1r10.c
    lrf_rfe_binary_genfsk_nopll_cc23x1r10.c
    lrf_rfe_binary_ieee_cc23x1r10.c
    lrf_rfe_binary_ieee_nopll_cc23x1r10.c
)

list(TRANSFORM SOURCES_RF_PATCHES PREPEND rf_patches/)
