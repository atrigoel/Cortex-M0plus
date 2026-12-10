/**
 * ILI9488 display initialization and red-screen test using SPI1.
 *
 * Wiring (SPI1):
 *   PA5 -> SCK
 *   PA6 -> MISO (optional)
 *   PA7 -> MOSI
 *
 * Display control:
 *   PA4 -> CS
 *   PA1 -> DC
 *   PA2 -> RESET
 *
 * The display supports either RGB565 or RGB888 input through the
 * ILI9488_COLOR_FORMAT setting.
 */

#include "stm32g0xx.h"
#include <gfx.h>
#include <ibmplexmono_regular.h>

#define LCD_CS_PIN   4U
#define LCD_DC_PIN   1U
#define LCD_RST_PIN  2U

#define LCD_WIDTH    480U
#define LCD_HEIGHT   320U

#define ILI9488_RGB565 0U
#define ILI9488_RGB888 1U
#define ILI9488_COLOR_FORMAT ILI9488_RGB888

#if (ILI9488_COLOR_FORMAT != ILI9488_RGB565) && \
    (ILI9488_COLOR_FORMAT != ILI9488_RGB888)
#error "ILI9488_COLOR_FORMAT must be ILI9488_RGB565 or ILI9488_RGB888"
#endif

static void delay_ms(uint32_t milliseconds)
{
    for (uint32_t ms = 0U; ms < milliseconds; ++ms)
    {
        for (volatile uint32_t i = 0U; i < 4000U; ++i)
        {
        }
    }
}

static void gpio_output(GPIO_TypeDef *gpio, uint32_t pin)
{
    gpio->MODER = (gpio->MODER & ~(3UL << (pin * 2U))) |
                  (1UL << (pin * 2U));
    gpio->OTYPER &= ~(1UL << pin);
    gpio->PUPDR &= ~(3UL << (pin * 2U));
    gpio->OSPEEDR |= (3UL << (pin * 2U));
}

static inline void lcd_cs_low(void)
{
    GPIOA->BSRR = (1UL << (LCD_CS_PIN + 16U));
}

static inline void lcd_cs_high(void)
{
    GPIOA->BSRR = (1UL << LCD_CS_PIN);
}

static inline void lcd_dc_command(void)
{
    GPIOA->BSRR = (1UL << (LCD_DC_PIN + 16U));
}

static inline void lcd_dc_data(void)
{
    GPIOA->BSRR = (1UL << LCD_DC_PIN);
}

static void spi_set_8bit(void)
{
    while ((SPI1->SR & SPI_SR_BSY) != 0U)
    {
    }

    SPI1->CR2 = (SPI1->CR2 & ~(SPI_CR2_DS_Msk | SPI_CR2_FRXTH)) |
                (SPI_CR2_DS_0 | SPI_CR2_DS_1 | SPI_CR2_DS_2) |
                SPI_CR2_FRXTH;
}

static void spi_set_16bit(void)
{
    while ((SPI1->SR & SPI_SR_BSY) != 0U)
    {
    }

    SPI1->CR2 = (SPI1->CR2 & ~(SPI_CR2_DS_Msk | SPI_CR2_FRXTH)) |
                (SPI_CR2_DS_0 | SPI_CR2_DS_1 |
                 SPI_CR2_DS_2 | SPI_CR2_DS_3);
}

static void spi_write_byte(uint8_t byte)
{
    spi_set_8bit();

    while ((SPI1->SR & SPI_SR_TXE) == 0U)
    {
    }

    *(volatile uint8_t *)&SPI1->DR = byte;

    while ((SPI1->SR & SPI_SR_BSY) != 0U)
    {
    }

    if ((SPI1->SR & SPI_SR_RXNE) != 0U)
    {
        (void)SPI1->DR;
    }
}

static void spi_write_16bit(uint16_t word)
{
    spi_set_16bit();

    while ((SPI1->SR & SPI_SR_TXE) == 0U)
    {
    }

    SPI1->DR = word;

    while ((SPI1->SR & SPI_SR_BSY) != 0U)
    {
    }

    if ((SPI1->SR & SPI_SR_RXNE) != 0U)
    {
        (void)SPI1->DR;
    }
}

static void spi_write_four_bytes(const uint8_t bytes[4])
{
    spi_write_16bit((uint16_t)(((uint16_t)bytes[0] << 8U) |
                               (uint16_t)bytes[1]));
    spi_write_16bit((uint16_t)(((uint16_t)bytes[2] << 8U) |
                               (uint16_t)bytes[3]));
}

static void lcd_write_command(uint8_t command)
{
    lcd_dc_command();
    lcd_cs_low();
    spi_write_byte(command);
    lcd_cs_high();
}

static void lcd_write_command_data(uint8_t command,
                                   const uint8_t *data,
                                   uint32_t data_length)
{
    lcd_write_command(command);

    if (data_length != 0U)
    {
        lcd_dc_data();
        lcd_cs_low();

        uint32_t i = 0U;
        while (i + 4U <= data_length)
        {
            spi_write_four_bytes(&data[i]);
            i += 4U;
        }

        while (i < data_length)
        {
            spi_write_byte(data[i]);
            ++i;
        }

        lcd_cs_high();
    }
}

static void lcd_reset(void)
{
    GPIOA->BSRR = (1UL << (LCD_RST_PIN + 16U));
    delay_ms(20U);
    GPIOA->BSRR = (1UL << LCD_RST_PIN);
    delay_ms(120U);
}

static void lcd_set_address_window(uint16_t x0,
                                   uint16_t y0,
                                   uint16_t x1,
                                   uint16_t y1)
{
    const uint8_t column_data[] =
    {
        (uint8_t)(x0 >> 8U), (uint8_t)x0,
        (uint8_t)(x1 >> 8U), (uint8_t)x1
    };
    const uint8_t page_data[] =
    {
        (uint8_t)(y0 >> 8U), (uint8_t)y0,
        (uint8_t)(y1 >> 8U), (uint8_t)y1
    };

    lcd_write_command_data(0x2AU, column_data, sizeof(column_data));
    lcd_write_command_data(0x2BU, page_data, sizeof(page_data));
    lcd_write_command(0x2CU);
}

static void lcd_init(void)
{
    lcd_reset();

    lcd_write_command(0x01U);
    delay_ms(120U);

    lcd_write_command(0x28U);

    static const uint8_t positive_gamma[] =
    {
        0x00U, 0x03U, 0x09U, 0x08U, 0x16U, 0x0AU,
        0x3FU, 0x78U, 0x4CU, 0x09U, 0x0AU, 0x08U,
        0x16U, 0x1AU, 0x0FU
    };
    lcd_write_command_data(0xE0U, positive_gamma,
                           sizeof(positive_gamma));

    static const uint8_t negative_gamma[] =
    {
        0x00U, 0x16U, 0x19U, 0x03U, 0x0FU, 0x05U,
        0x32U, 0x45U, 0x46U, 0x04U, 0x0EU, 0x0DU,
        0x35U, 0x37U, 0x0FU
    };
    lcd_write_command_data(0xE1U, negative_gamma,
                           sizeof(negative_gamma));

    static const uint8_t madctl[] = {0xE8U};
    lcd_write_command_data(0x36U, madctl, sizeof(madctl));

    static const uint8_t pixel_format[] = {0x66U};
    lcd_write_command_data(0x3AU, pixel_format, sizeof(pixel_format));

    static const uint8_t interface_mode[] = {0x80U};
    lcd_write_command_data(0xB0U, interface_mode, sizeof(interface_mode));

    static const uint8_t frame_rate[] = {0xA0U};
    lcd_write_command_data(0xB1U, frame_rate, sizeof(frame_rate));

    static const uint8_t display_inversion[] = {0x02U};
    lcd_write_command_data(0xB4U, display_inversion,
                           sizeof(display_inversion));

    static const uint8_t display_function[] = {0x02U, 0x02U, 0x3BU};
    lcd_write_command_data(0xB6U, display_function,
                           sizeof(display_function));

    static const uint8_t entry_mode[] = {0xC6U};
    lcd_write_command_data(0xB7U, entry_mode, sizeof(entry_mode));

    static const uint8_t power_control_1[] = {0x17U, 0x15U};
    lcd_write_command_data(0xC0U, power_control_1,
                           sizeof(power_control_1));

    static const uint8_t power_control_2[] = {0x41U};
    lcd_write_command_data(0xC1U, power_control_2,
                           sizeof(power_control_2));

    static const uint8_t vcom[] = {0x00U, 0x12U, 0x80U};
    lcd_write_command_data(0xC5U, vcom, sizeof(vcom));

    static const uint8_t image_function[] = {0x00U};
    lcd_write_command_data(0xE9U, image_function,
                           sizeof(image_function));
    lcd_write_command_data(0xF7U,
                           (const uint8_t[]){0xA9U, 0x51U, 0x2CU, 0x82U},
                           4U);

    lcd_write_command(0x11U);
    delay_ms(120U);
    lcd_write_command(0x29U);
    delay_ms(20U);
}

// static void lcd_fill_red(void)
// {
//     lcd_set_address_window(0U, 0U, LCD_WIDTH - 1U, LCD_HEIGHT - 1U);

//     lcd_dc_data();
//     lcd_cs_low();
//     for (uint32_t i = 0U; i < LCD_WIDTH * LCD_HEIGHT; ++i)
//     {
//         spi_write_byte(0xFFU);
//         spi_write_byte(0x00U);
//         spi_write_byte(0x00U);
//     }
//     lcd_cs_high();
// }

static void lcd_write_color(uint32_t color)
{
#if ILI9488_COLOR_FORMAT == ILI9488_RGB565
    uint32_t red = (color >> 16U) & 0xFFU;
    uint32_t green = (color >> 8U) & 0xFFU;
    uint32_t blue = color & 0xFFU;

    uint32_t red5 = red >> 3U;
    uint32_t green6 = green >> 2U;
    uint32_t blue5 = blue >> 3U;

    spi_write_byte((uint8_t)((red5 * 255U + 15U) / 31U));
    spi_write_byte((uint8_t)((green6 * 255U + 31U) / 63U));
    spi_write_byte((uint8_t)((blue5 * 255U + 15U) / 31U));
#else
    spi_write_byte((uint8_t)(color >> 16U));
    spi_write_byte((uint8_t)(color >> 8U));
    spi_write_byte((uint8_t)color);
#endif
}

void draw_pixel(uint16_t x, uint16_t y, uint32_t color)
{
    if ((x >= LCD_WIDTH) || (y >= LCD_HEIGHT))
    {
        return;
    }

    lcd_set_address_window(x, y, x, y);
    lcd_dc_data();
    lcd_cs_low();
    lcd_write_color(color);
    lcd_cs_high();
}

void draw_hline(uint16_t x, uint16_t y, uint16_t length, uint32_t color)
{
    if ((x >= LCD_WIDTH) || (y >= LCD_HEIGHT))
    {
        return;
    }

    if (length == 0U)
    {
        return;
    }

    if ((uint32_t)x + length > LCD_WIDTH)
    {
        length = LCD_WIDTH - x;
    }

    //lcd_set_address_window(x, y, (uint16_t)(x + length - 1U), y);
    //lcd_dc_data();
    //lcd_cs_low();

    for (uint16_t i = 0U; i < length; ++i)
    {
        draw_pixel(x + i, y, color);
    }

    //lcd_cs_high();
}

void draw_vline(uint16_t x, uint16_t y, uint16_t length, uint32_t color)
{
    if ((x >= LCD_WIDTH) || (y >= LCD_HEIGHT))
    {
        return;
    }

    if (length == 0U)
    {
        return;
    }

    if ((uint32_t)y + length > LCD_HEIGHT)
    {
        length = LCD_HEIGHT - y;
    }

    //lcd_set_address_window(x, y, x, (uint16_t)(y + length - 1U));
    //lcd_dc_data();
    //lcd_cs_low();

    for (uint16_t i = 0U; i < length; ++i)
    {
        draw_pixel(x, y + i, color);
    }

    //lcd_cs_high();
}

void draw_fill_rectangle(uint16_t x, uint16_t y, uint16_t width, uint16_t height, uint32_t color)
{
    if ((x >= LCD_WIDTH) || (y >= LCD_HEIGHT))
    {
        return;
    }

    if (width == 0U || height == 0U)
    {
        return;
    }

    if ((uint32_t)x + width > LCD_WIDTH)
    {
        width = LCD_WIDTH - x;
    }

    if ((uint32_t)y + height > LCD_HEIGHT)
    {
        height = LCD_HEIGHT - y;
    }

    lcd_set_address_window(x, y, (uint16_t)(x + width - 1U), (uint16_t)(y + height - 1U));
    lcd_dc_data();
    lcd_cs_low();

    for (uint16_t i = 0U; i < height; ++i)
    {
        for (uint16_t j = 0U; j < width; ++j)
        {
            lcd_write_color(color);
        }
    }

    lcd_cs_high();
}

void draw_rectangle(uint16_t x, uint16_t y, uint16_t width, uint16_t height, uint32_t color)
{
    if (width == 0U || height == 0U)
    {
        return;
    }

    draw_hline(x, y, width, color);
    draw_hline(x, y + height - 1U, width, color);
    draw_vline(x, y, height, color);
    draw_vline(x + width - 1U, y, height, color);
}


void get_string(char *buffer, uint8_t size, int voltage)
{
    int units = voltage / 1000;
    int milli = voltage % 1000;
    int i = 0;
    for (i = 0; i < size - 1 && (units > 0 ); ++i)
    {
        buffer[i] = (units > 0) ? '0' + (units % 10) : '0';
        units /= 10;
    }
    buffer[i++] = '.';
    for (int j = 0; j < 3; ++j)
    {
        buffer[i++] = '0' + (milli / 100);
        milli = (milli % 100) * 10;
    }
    buffer[i++] = ' ';
    buffer[i++] = 'V';
    buffer[i++] = 'M';
    buffer[i++] = 'a';
    buffer[i++] = 'x';
    buffer[i] = '\0';
}

int main(void)
{
    RCC->IOPENR |= RCC_IOPENR_GPIOAEN;
    RCC->APBENR2 |= RCC_APBENR2_SPI1EN;
    (void)RCC->IOPENR;
    (void)RCC->APBENR2;

    gpio_output(GPIOA, LCD_CS_PIN);
    gpio_output(GPIOA, LCD_DC_PIN);
    gpio_output(GPIOA, LCD_RST_PIN);
    lcd_cs_high();

    /* PA5/SCK, PA6/MISO, and PA7/MOSI use alternate function 0. */
    GPIOA->MODER &= ~((3UL << 10U) | (3UL << 12U) | (3UL << 14U));
    GPIOA->MODER |= (2UL << 10U) | (2UL << 12U) | (2UL << 14U);
    GPIOA->AFR[0] &= ~((0xFUL << 20U) | (0xFUL << 24U) |
                       (0xFUL << 28U));
    GPIOA->OSPEEDR |= (3UL << 10U) | (3UL << 12U) | (3UL << 14U);

    SPI1->CR1 = 0U;
    SPI1->CR2 = SPI_CR2_DS_0 | SPI_CR2_DS_1 | SPI_CR2_DS_2 |
                SPI_CR2_FRXTH;
    SPI1->CR1 = SPI_CR1_MSTR | SPI_CR1_SSM | SPI_CR1_SSI |
                (0U << SPI_CR1_BR_Pos);
    SPI1->CR1 |= SPI_CR1_SPE;

    lcd_init();
    //lcd_fill_red();
    draw_fill_rectangle(0, 0, LCD_WIDTH, LCD_HEIGHT, 0xFF0000U);
    //draw_rectangle(10, 10, 100, 50, 0x00FF00U);
    //gfx_draw_fill_rect(0,0, 160, LCD_HEIGHT, 0xFF0000U);
    //gfx_draw_fill_rect(160,0, 160, LCD_HEIGHT, 0x00FF00U);
    //gfx_draw_fill_rect(320,0, 160, LCD_HEIGHT, 0x0000FFU);
    gfx_fill_circle(25,25, 20, 0xFFFF00U);
    //gfx_draw_string(20,100,"0123.456 VMax", 0xFFFF00U, 0x000000U, &IBMPlexMono_32);
    for (int i = 0; i < 100000; i++)
    {
        static int voltage = 1234; // Example voltage value
        char buffer[32];
        get_string(buffer, sizeof(buffer), voltage);
        draw_fill_rectangle(20,100,300,40,0x0000FFU);
        gfx_draw_string(20, 100, buffer, 0xFFFF00U, 0x0000FFU, &IBMPlexMono_32);
        voltage += 1; // Increment voltage for demonstration purposes
        delay_ms(0000);
    }

    for (;;)
    {
    }
}