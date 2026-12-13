#include "ILI9486.h"
#include "font.h" // Підключаємо вашу структуру LCD_FontDef
/**
  * @brief  Отправка 8-битной команды в дисплей
  */
void ILI9486_WriteCmd(uint8_t cmd) {
    ILI9486_RS_CMD();
    ILI9486_CS_LOW();
    ILI9486_WriteBus(cmd);
    ILI9486_WR_LOW();
    __NOP(); // Стабилизация шины ~14 нс на частоте 70 МГц
    ILI9486_WR_HIGH();
    ILI9486_CS_HIGH();
}

/**
  * @brief  Отправка 8-битного байта данных в дисплей
  */
void ILI9486_WriteData(uint8_t data) {
    ILI9486_RS_DATA();
    ILI9486_CS_LOW();
    ILI9486_WriteBus(data);
    ILI9486_WR_LOW();
    __NOP();
    ILI9486_WR_HIGH();
    ILI9486_CS_HIGH();
}

/**
  * @brief  Установка прямоугольного окна для последующей заливки данными GRAM
  */
void ILI9486_SetAddressWindow(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1) {
    ILI9486_WriteCmd(0x2A); // Column Address Set
    ILI9486_WriteData(x0 >> 8);
    ILI9486_WriteData(x0 & 0xFF);
    ILI9486_WriteData(x1 >> 8);
    ILI9486_WriteData(x1 & 0xFF);

    ILI9486_WriteCmd(0x2B); // Page Address Set
    ILI9486_WriteData(y0 >> 8);
    ILI9486_WriteData(y0 & 0xFF);
    ILI9486_WriteData(y1 >> 8);
    ILI9486_WriteData(y1 & 0xFF);

    ILI9486_WriteCmd(0x2C); // Memory Write
}

/**
  * @brief  Полный цикл аппаратного сброса и инициализации ILI9486
  */
void ILI9486_Init(void) {
	// Принудительно выставляем RD в 1 (лог. единица), чтобы отключить режим чтения
	    ILI9486_RD_HIGH();
    // Аппаратный сброс контроллера через вывод RST
    HAL_GPIO_WritePin(ILI9486_CTRL_PORT, ILI9486_PIN_RST, GPIO_PIN_RESET);
    HAL_Delay(50);
    HAL_GPIO_WritePin(ILI9486_CTRL_PORT, ILI9486_PIN_RST, GPIO_PIN_SET);
    HAL_Delay(120);

    ILI9486_WriteCmd(0x11); // Sleep Out
    HAL_Delay(120);

    ILI9486_WriteCmd(0x3A); // Interface Pixel Format
    ILI9486_WriteData(0x55); // 16-бит/пиксель (RGB565)

    ILI9486_WriteCmd(0x36); // Memory Access Control
    //ILI9486_WriteData(0x48); // Книжная ориентация
    ILI9486_WriteData(0x28); // Книжная ориентация

    ILI9486_WriteCmd(0xC2); // Power Control 3
    ILI9486_WriteData(0x44);

    ILI9486_WriteCmd(0xC5); // VCOM Control
    ILI9486_WriteData(0x00); 
    ILI9486_WriteData(0x00); 
    ILI9486_WriteData(0x00); 
    ILI9486_WriteData(0x00);

    ILI9486_WriteCmd(0x29); // Display On
    HAL_Delay(20);
}

/**
  * @brief  Быстрое заполнение всего экрана одним цветом
  */
void ILI9486_Clear(uint16_t color) {
    ILI9486_FillRect(0, 0, ILI9486_WIDTH, ILI9486_HEIGHT, color);
}

/**
  * @brief  Вывод одной точки на экран (Низкий FPS при частом одиночном вызове)
  */
void ILI9486_DrawPixel(uint16_t x, uint16_t y, uint16_t color) {
    if (x >= ILI9486_WIDTH || y >= ILI9486_HEIGHT) return;
    
    ILI9486_SetAddressWindow(x, y, x, y);
    
    ILI9486_WriteData(color >> 8);
    ILI9486_WriteData(color & 0xFF);
}

/**
  * @brief  Высокоскоростное заполнение прямоугольной области (Защищено от FreeRTOS)
  */
void ILI9486_FillRect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color) {
    if ((x >= ILI9486_WIDTH) || (y >= ILI9486_HEIGHT)) return;
    if ((x + w - 1) >= ILI9486_WIDTH)  w = ILI9486_WIDTH - x;
    if ((y + h - 1) >= ILI9486_HEIGHT) h = ILI9486_HEIGHT - y;

    uint8_t hi = color >> 8;
    uint8_t lo = color & 0xFF;
    uint32_t total_pixels = w * h;

    ILI9486_SetAddressWindow(x, y, x + w - 1, y + h - 1);

    // Пауза планировщика задач для обеспечения монопольного доступа к регистрам
    //taskENTER_CRITICAL();

    ILI9486_RS_DATA(); 
    ILI9486_CS_LOW();

    for (uint32_t i = 0; i < total_pixels; i++) {
        // Запись старшего байта цвета
        ILI9486_WriteBus(hi);
        ILI9486_CTRL_PORT->BSRR = (uint32_t)ILI9486_PIN_WR << 16; // WR = 0  
        ILI9486_CTRL_PORT->BSRR = ILI9486_PIN_WR;                 // WR = 1
        
        // Запись младшего байта цвета
        ILI9486_WriteBus(lo);
        ILI9486_CTRL_PORT->BSRR = (uint32_t)ILI9486_PIN_WR << 16; // WR = 0  
        ILI9486_CTRL_PORT->BSRR = ILI9486_PIN_WR;                 // WR = 1
    }

    ILI9486_CS_HIGH();
    
    // Возвращаем процессор под управление операционной системы
    //taskEXIT_CRITICAL();
}


