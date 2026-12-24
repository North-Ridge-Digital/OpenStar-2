/*
 * i2c_smbus_inline.h - user-space SMBus helpers as inlined into the Cirrus i2c tools.
 *
 * INFERRED: the originals (debug_read/debug_write/mac_read/mac_write/i2c_read/i2c_write .arm)
 * contain no calls to i2c_smbus_* functions; the ioctl(I2C_SMBUS = 0x720) argument blocks are
 * built inline with exactly the shape of the static inline helpers of the lm-sensors 3.x
 * <linux/i2c-dev.h> (read_write/command/size/data, block[0] = length, copy loop
 * `for (i = 1; i <= data.block[0]; i++) values[i-1] = data.block[i]`, I2C_SMBUS_I2C_BLOCK_BROKEN (6)
 * for block writes and I2C_SMBUS_I2C_BLOCK_DATA (8) for block reads of length != 32). The error
 * string "i2c_smbus_write_i2c_block_data" in debug_write/mac_write names the helper.
 * The kernel-exported <linux/i2c-dev.h> of the 2009q1 sysroot has no inline helpers, so they are
 * reproduced here (same semantics, written from the observed code).
 */
#ifndef CIRRUS_I2C_SMBUS_INLINE_H
#define CIRRUS_I2C_SMBUS_INLINE_H

#include <sys/ioctl.h>
#include <linux/types.h>
#include <linux/i2c.h>
#include <linux/i2c-dev.h>

static inline __s32 i2c_smbus_access(int file, char read_write, __u8 command,
                                     int size, union i2c_smbus_data *data)
{
    struct i2c_smbus_ioctl_data args;

    args.read_write = read_write;
    args.command = command;
    args.size = size;
    args.data = data;
    return ioctl(file, I2C_SMBUS, &args);
}

static inline __s32 i2c_smbus_read_byte_data(int file, __u8 command)
{
    union i2c_smbus_data data;

    if (i2c_smbus_access(file, I2C_SMBUS_READ, command, I2C_SMBUS_BYTE_DATA, &data))
        return -1;
    else
        return 0x0FF & data.byte;
}

static inline __s32 i2c_smbus_write_byte_data(int file, __u8 command, __u8 value)
{
    union i2c_smbus_data data;

    data.byte = value;
    return i2c_smbus_access(file, I2C_SMBUS_WRITE, command, I2C_SMBUS_BYTE_DATA, &data);
}

static inline __s32 i2c_smbus_read_i2c_block_data(int file, __u8 command, __u8 length, __u8 *values)
{
    union i2c_smbus_data data;
    int i;

    if (length > 32)
        length = 32;
    data.block[0] = length;
    if (i2c_smbus_access(file, I2C_SMBUS_READ, command,
                         length == 32 ? I2C_SMBUS_I2C_BLOCK_BROKEN : I2C_SMBUS_I2C_BLOCK_DATA, &data))
        return -1;
    for (i = 1; i <= data.block[0]; i++)
        values[i - 1] = data.block[i];
    return data.block[0];
}

static inline __s32 i2c_smbus_write_i2c_block_data(int file, __u8 command, __u8 length,
                                                   const __u8 *values)
{
    union i2c_smbus_data data;
    int i;

    if (length > 32)
        length = 32;
    for (i = 1; i <= length; i++)
        data.block[i] = values[i - 1];
    data.block[0] = length;
    return i2c_smbus_access(file, I2C_SMBUS_WRITE, command, I2C_SMBUS_I2C_BLOCK_BROKEN, &data);
}

#endif
