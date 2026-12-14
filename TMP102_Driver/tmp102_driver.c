
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/i2c.h>
#include <linux/hwmon.h>
#include <linux/err.h>

#define TMP102_REG_TEMP 0x00

struct tmp102_data {
    struct i2c_client *client;
};

/* Read and convert the temperature register. */
static int tmp102_read(struct device *dev,
                       enum hwmon_sensor_types type,
                       u32 attr, int channel, long *val)
{
    struct tmp102_data *data = dev_get_drvdata(dev);
    s16 raw;
    int ret;

    if (type != hwmon_temp || attr != hwmon_temp_input || channel != 0)
        return -EOPNOTSUPP;

    /* TMP102 sends the most significant byte first. */
    ret = i2c_smbus_read_word_swapped(data->client, TMP102_REG_TEMP);
    if (ret < 0)
        return ret;

    /* Temperature occupies bits 15 through 4 in normal mode. */
    raw = (s16)ret;
    raw >>= 4;

    /* Convert to millidegrees Celsius. */
    *val = (long)raw * 625 / 10;

    return 0;
}

static umode_t tmp102_is_visible(const void *data,
                                enum hwmon_sensor_types type,
                                u32 attr, int channel)
{
    if (type == hwmon_temp && attr == hwmon_temp_input && channel == 0)
        return 0444;

    return 0;
}

static const struct hwmon_ops tmp102_hwmon_ops = {
    .is_visible = tmp102_is_visible,
    .read = tmp102_read,
};

static const struct hwmon_channel_info * const tmp102_info[] = {
    HWMON_CHANNEL_INFO(temp, HWMON_T_INPUT),
    NULL
};

static const struct hwmon_chip_info tmp102_chip_info = {
    .ops = &tmp102_hwmon_ops,
    .info = tmp102_info,
};

static int tmp102_probe(struct i2c_client *client)
{
    struct device *hwmon_dev;
    struct tmp102_data *data;

    if (!i2c_check_functionality(client->adapter,
                                 I2C_FUNC_SMBUS_READ_WORD_DATA))
        return -EOPNOTSUPP;

    data = devm_kzalloc(&client->dev, sizeof(*data), GFP_KERNEL);
    if (!data)
        return -ENOMEM;

    data->client = client;
    i2c_set_clientdata(client, data);

    hwmon_dev = devm_hwmon_device_register_with_info(
        &client->dev,
        "tmp102_custom",
        data,
        &tmp102_chip_info,
        NULL
    );

    if (IS_ERR(hwmon_dev))
        return PTR_ERR(hwmon_dev);

    dev_info(&client->dev, "TMP102 custom driver registered\n");

    return 0;
}

static const struct i2c_device_id tmp102_id[] = {
    { "tmp102_custom", 0 },
    { }
};
MODULE_DEVICE_TABLE(i2c, tmp102_id);

static struct i2c_driver tmp102_driver = {
    .driver = {
        .name = "tmp102_custom",
    },
    .probe = tmp102_probe,
    .id_table = tmp102_id,
};

module_i2c_driver(tmp102_driver);

MODULE_AUTHOR("Naveed");
MODULE_DESCRIPTION("Custom TMP102 I2C temperature sensor driver");
MODULE_LICENSE("GPL");
