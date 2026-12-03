#include <stdio.h>
#include <unistd.h>
#include "system.h"
#include "altera_avalon_pio_regs.h"
#include "altera_avalon_i2c.h"

int main(void)
{
	printf("FUNCIOOOOOOOOOONAAAAAAAAAAA\n");
    ALT_AVALON_I2C_DEV_t *i2c;
    alt_u8 tx[2];
    alt_u8 rx[6];
    alt_16 x;

    i2c = alt_avalon_i2c_open("/dev/i2c_0");
    alt_avalon_i2c_master_target_set(i2c, 0x53);

    tx[0] = 0x00;
    alt_avalon_i2c_master_tx_rx(i2c, tx, 1, rx, 1, ALT_AVALON_I2C_NO_INTERRUPTS);
    printf("id = %x\n", rx[0]);

    tx[0] = 0x2D;
    tx[1] = 0x08;
	printf("antes do master_tx\n");

    alt_avalon_i2c_master_tx(i2c, tx, 2, ALT_AVALON_I2C_NO_INTERRUPTS);
    ALT_AVALON_I2C_STATUS_CODE status;

    while (1)
    {
    	printf("in while");
        tx[0] = 0x32;
        status = alt_avalon_i2c_master_tx_rx(i2c, tx, 1, rx, 6, ALT_AVALON_I2C_NO_INTERRUPTS);
        if (status != ALT_AVALON_I2C_SUCCESS)
        {
            printf("Erro I2C: %d\n", status);
            usleep(100000);
        }

        x = (int16_t)(((uint16_t)rx[1] << 8) | rx[0]);
        printf("valor do x = %d\n", x);

        IOWR_ALTERA_AVALON_PIO_DATA(PIO_0_BASE, 0x01);
        usleep(100000); // 100 ms para não saturar JTAG UART
    }

    //return 0;
}
