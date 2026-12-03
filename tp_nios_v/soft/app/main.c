#include <stdio.h>
#include <unistd.h>
#include "system.h"
#include "altera_avalon_pio_regs.h"
#include "altera_avalon_i2c.h"


static int adxl_read(alt_u8 reg, alt_u8 *data, alt_u32 len)
{
    return alt_avalon_i2c_master_tx_rx(i2c, &reg, 1, data, len,
                                       ALT_AVALON_I2C_NO_INTERRUPTS);
}

static int adxl_read_xyz(alt_16 *x, alt_16 *y, alt_16 *z)
{
    alt_u8 d[6];
    int st = adxl_read(ADXL345_DATAX0, d, 6);
    *x = (alt_16)((d[1] << 8) | d[0]);
    *y = (alt_16)((d[3] << 8) | d[2]);
    *z = (alt_16)((d[5] << 8) | d[4]);
    return st;
}

static alt_u32 bubble(alt_16 a)
{
    int v = a;
    if (v < -ONE_G) v = -ONE_G;
    if (v >  ONE_G) v =  ONE_G;
    int idx = ((v + ONE_G) * NB_LEDS) / (2 * ONE_G + 1);   /* 0 .. NB_LEDS-1 */
    return 1u << idx;
}


int main(void)
{
    ALT_AVALON_I2C_DEV_t *i2c;
    alt_u8 tx[2];
    alt_u8 rx[6];
    alt_16 x;
    int leds;
    alt_16 x, y, z;


    i2c = alt_avalon_i2c_open("/dev/i2c_0");
    alt_avalon_i2c_master_target_set(i2c, 0x53);

    tx[0] = 0x00;
    alt_avalon_i2c_master_tx_rx(i2c, tx, 1, rx, 1, ALT_AVALON_I2C_NO_INTERRUPTS);
    printf("id = %x\n", rx[0]);

    tx[0] = 0x2D;
    tx[1] = 0x08;
    alt_avalon_i2c_master_tx(i2c, tx, 2, ALT_AVALON_I2C_NO_INTERRUPTS);

    while (1)
    {
        if (adxl_read_xyz(&x, &y, &z) == ALT_AVALON_I2C_SUCCESS){
            IOWR_ALTERA_AVALON_PIO_DATA(PIO_0_BASE, bubble(x));
            printf("Accelerator Data - X:      %d | Y:     %d| Z:     %d\n");
        }
        usleep(20000);
    }

    return 0;
}