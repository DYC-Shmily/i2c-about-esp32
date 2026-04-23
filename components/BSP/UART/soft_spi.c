#include "driver/gpio.h"
#include "soft_spi.h"
#include "esp_log.h"
static SemaphoreHandle_t s_soft_spi_mutex = NULL;

/* 临界区：防止 1 字节事务中途被本核中断严重打乱 */
static portMUX_TYPE s_soft_spi_lock = portMUX_INITIALIZER_UNLOCKED;
static const char *TAG="soft_spi";
static bool s_soft_spi_inited = false;
//延迟函数
static inline void soft_spi_delay_half(void)
{
    esp_rom_delay_us(SOFT_SPI_HALF_PERIOD_US);
}
//片选选择
static inline void soft_spi_cs(uint8_t value)
{
    gpio_set_level(SOFT_SPI_CS_PIN, value);
}
//时钟选择
static inline void soft_spi_sck(uint8_t value)
{
    gpio_set_level(SOFT_SPI_SCLK_PIN, value);
}
//主机输出1bit
static inline void soft_spi_mosi_write(uint32_t level)
{
    gpio_set_level(SOFT_SPI_MOSI_PIN, level ? 1 : 0);
}
//主机输入
static inline int soft_spi_miso_read(void)
{
    return gpio_get_level(SOFT_SPI_MISO_PIN);
}

static uint8_t soft_spi_shift_byte_locked(uint8_t tx)
{
    uint8_t rx = 0;

    for (int i = 0; i < 8; i++)
    {
        /* 先输出当前 bit（MSB first） */
        soft_spi_mosi_write((tx & 0x80) ? 1 : 0);

        soft_spi_delay_half();

        /* 上升沿到来，从机在这里采样 MOSI；主机也在这里采样 MISO */
        soft_spi_sck(1);

        soft_spi_delay_half();//延时一定时间让从机采样

        rx <<= 1;
        if (soft_spi_miso_read())
        {
            rx |= 0x01U;
        }

        /* 拉低，结束本 bit */
        soft_spi_sck(0);

        tx <<= 1;
    }

    /* 事务结束前把 MOSI 拉回低，避免残留高电平 */
    soft_spi_mosi_write(0);

    return rx;
}


esp_err_t soft_spi_init(void)
{
    gpio_config_t io_conf = {0};
    esp_err_t ret;

    /* 输出：CS / SCK / MOSI */
    io_conf.intr_type = GPIO_INTR_DISABLE;
    io_conf.mode = GPIO_MODE_OUTPUT;
    io_conf.pin_bit_mask =
        (1ULL << SOFT_SPI_CS_PIN) |
        (1ULL << SOFT_SPI_SCLK_PIN) |
        (1ULL << SOFT_SPI_MOSI_PIN);
    io_conf.pull_down_en = GPIO_PULLDOWN_DISABLE;
    io_conf.pull_up_en = GPIO_PULLUP_DISABLE;

    ret = gpio_config(&io_conf);
    if (ret != ESP_OK)
    {
        return ret;
    }

    /* 输入：MISO */
    io_conf.intr_type = GPIO_INTR_DISABLE;
    io_conf.mode = GPIO_MODE_INPUT;
    io_conf.pin_bit_mask = (1ULL << SOFT_SPI_MISO_PIN);
    io_conf.pull_down_en = GPIO_PULLDOWN_DISABLE;
    io_conf.pull_up_en = GPIO_PULLUP_DISABLE;

    ret = gpio_config(&io_conf);
    if (ret != ESP_OK)
    {
        return ret;
    }

    /* 初始空闲状态：Mode0 */
    soft_spi_cs(1);
    soft_spi_sck(0);
    soft_spi_mosi_write(0);

    if (s_soft_spi_mutex == NULL)
    {
        s_soft_spi_mutex = xSemaphoreCreateMutex();
        if (s_soft_spi_mutex == NULL)
        {
            return ESP_ERR_NO_MEM;
        }
    }

    s_soft_spi_inited = true;
    return ESP_OK;
}

esp_err_t soft_spi_transfer_byte(uint8_t tx, uint8_t *rx)
{
    uint8_t value = 0;
    ESP_LOGI(TAG, "1");
    if (s_soft_spi_inited == false)
    {
        return ESP_ERR_INVALID_STATE;
    }
    if (rx == NULL)
    {
        return ESP_ERR_INVALID_ARG;
    }

    if (xSemaphoreTake(s_soft_spi_mutex, pdMS_TO_TICKS(SOFT_SPI_MUTEX_TIMEOUT_MS)) != pdTRUE)
    {
        return ESP_ERR_TIMEOUT;
    }
    ESP_LOGI(TAG, "4");
    /* 只保护一个字节事务，范围尽量小 */
    portENTER_CRITICAL(&s_soft_spi_lock);
    soft_spi_cs(0);
    soft_spi_delay_half();
    value = soft_spi_shift_byte_locked(tx);
    soft_spi_delay_half();
    soft_spi_cs(1);

    portEXIT_CRITICAL(&s_soft_spi_lock);

    xSemaphoreGive(s_soft_spi_mutex);
    ESP_LOGI(TAG, "5");
    *rx = value;
    return ESP_OK;
}

esp_err_t soft_stm32_writebyte(uint8_t tx)
{
    uint8_t dummy_rx = 0;
    return soft_spi_transfer_byte(tx, &dummy_rx);
}

esp_err_t soft_stm32_readbyte(uint8_t *rx)
{
    if (rx == NULL)
    {
        return ESP_ERR_INVALID_ARG;
    }

    /* 主机发 dummy，带出从机已准备好的状态字 */
    return soft_spi_transfer_byte(0xFF, rx);
}

esp_err_t soft_stm32_write_then_read(uint8_t tx, uint8_t *rx, TickType_t wait_ticks)
{
    esp_err_t ret;

    if (rx == NULL)
    {
        return ESP_ERR_INVALID_ARG;
    }

    ret = soft_stm32_writebyte(tx);
    if (ret != ESP_OK)
    {
        return ret;
    }

    if (wait_ticks > 0)
    {
        vTaskDelay(wait_ticks);
    }

    ret = soft_stm32_readbyte(rx);
    return ret;
}