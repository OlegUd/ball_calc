# Проблемма GY-87

GY-87 на борту несёт:

- аксел/гироскоп MPU6050
- Барометр BPM180
- Магнетометр HMC5883L

Хочу описать особенность данного модуля - сразу после включения на шине i2c не видно магнетометра.
Аксел и барометр прицеплены к основной шине i2c, а магнетометр - на вторичной i2c шине MPU6050:

```txt
[v2r] ---*---> MPU6050 ---> HMC5883L
          \
           \---> BPM180
```

После старта MPU6050 не пропускает ничего из внешней шины во вторичную, самолично пожирая тактирующий сигнал и данные.
HMC5883L ничего не получает от хоста.
По даташиту, чтобы хост увидел устройства на вторично шине, MPU6050 надо переключить в режим `i2c bypass` путём установки бита 2 регистра `55`
Это равносильно тому, что лини SCL и SDA обоих шин соедияются внутри MPU6050. Вот буквы из даташита:

> 4.15 Register 55 – INT Pin / Bypass Enable Configuration INT_PIN_CFG
>
> When I2C_BYPASS_EN is equal to 1 and I2C_MST_EN (Register 106 bit[5]) is equal to 0, the host
> application processor will be able to directly access the auxiliary I2C bus of the MPU-60X0\. When
> this bit is equal to 0, the host application processor will not be able to directly access the auxiliary I2C
> bus of the MPU-60X0 regardless of the state of I2C_MST_EN.

Магнитометр на этой плате прицеплен к шине гироскопа, который при включении не пропускает данные от магнитометра. Решилось все переводом гироскопа в режим `bypass`:

```cpp
mpu6050.setI2CBypassEnabled(true);
```
