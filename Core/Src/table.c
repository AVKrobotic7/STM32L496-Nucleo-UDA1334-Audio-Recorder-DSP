//AVKrobotics

#include "table.h"
#include "ILI9486.h"
#include "font.h"

// Додатковий макрос кольору для гарної заливки шапки (темно-сірий колір у форматі RGB565)
#define ILI9486_DARKGRAY    0x39E7

/**
  * @brief  Отрисовка идеальной графической сетки таблицы (4 столбца, шапка + 13 строк данных)
  */
void ILI9486_DrawScreenTable(uint16_t line_color, uint16_t bg_color) {
    uint16_t screen_w = ILI9486_WIDTH;  // 320
    uint16_t screen_h = ILI9486_HEIGHT; // 480
    uint16_t col_w = 80;                // 4 столбца по 80 пикселей
    uint16_t row_h = 34;                // Новая высота строки для размещения 14 секций
    uint8_t line_thickness = 2;         // Толщина обычных линий

    // 1. Делаем другую заливку (фоновый цвет) специально для ячеек шапки (первые 34 пикселя в высоту)
    // Закрашиваем прямоугольник шапки перед прорисовкой линий, чтобы текст не сливался
    ILI9486_FillRect(0, 0, screen_w, row_h, ILI9486_DARKGRAY);

    // 2. Рисуем вертикальные разделители колонок сплошными линиями
    for (uint8_t col = 1; col < 4; col++) {
        uint16_t x_pos = col * col_w;
        ILI9486_FillRect(x_pos, 0, line_thickness, screen_h, line_color);
    }

    // 3. Рисуем горизонтальные разделители строк (Шапка + 13 строк данных)
    for (uint8_t row = 1; row <= 14; row++) {
        uint16_t y_pos = row * row_h;
        if (y_pos >= screen_h) y_pos = screen_h - line_thickness; // Фиксация нижней рамки
        
        // ОСОБЕННОСТЬ: Если это первая строка (под шапкой) — делаем двойную линию
        if (row == 1) {
            // Первая линия двойной черты
            ILI9486_FillRect(0, y_pos - 2, screen_w, 2, line_color);
            // Просвет между ними фоновым цветом шапки
            ILI9486_FillRect(0, y_pos, screen_w, 2, bg_color);
            // Вторая линия двойной черты
            ILI9486_FillRect(0, y_pos + 2, screen_w, 2, line_color);
        } else {
            // Все остальные строки разделяем обычной одиночной линией
            ILI9486_FillRect(0, y_pos, screen_w, line_thickness, line_color);
        }
    }
}

/**
  * @brief  Заполнение 13 просторных строк и выделенной шапки цифровыми данными
  */
void ILI9486_FillTableTestData(void) {
    // 1. Выводим текст в шапку таблицы (Строка 0, центрирование внутри высоты 34 пикселя, Y = 13)
    // Цвет фона для текста шапки указываем ILI9486_DARKGRAY, чтобы вокруг букв не было синих квадратов
    ILI9486_DrawString(30,  13, "ID",   &Font_5x8, 1, ILI9486_YELLOW, ILI9486_DARKGRAY);
    ILI9486_DrawString(100, 13, "DATA", &Font_5x8, 1, ILI9486_YELLOW, ILI9486_DARKGRAY);
    ILI9486_DrawString(180, 13, "STAT", &Font_5x8, 1, ILI9486_YELLOW, ILI9486_DARKGRAY);
    ILI9486_DrawString(260, 13, "TIME", &Font_5x8, 1, ILI9486_YELLOW, ILI9486_DARKGRAY);

    // 2. Заполняем 13 строк данными (Высота строки 34 пикселя)
    // Смещение вниз: высота шапки (34) + центрирование текста внутри строки данных (13)
    uint16_t start_y = 34 + 13;
    char id_str[3]; // Текстовый буфер под номер строки

    for (uint8_t i = 0; i < 13; i++) {
        uint16_t current_y = start_y + (i * 34);
        
        // Формирование номера строки "01" - "13"
        id_str[0] = '0' + ((i + 1) / 10);
        id_str[1] = '0' + ((i + 1) % 10);
        id_str[2] = '\0';
        
        // Столбец 1: ID
        ILI9486_DrawString(30, current_y, id_str, &Font_5x8, 1, ILI9486_WHITE, ILI9486_BLUE);
        
        // Столбец 2: DATA (крупный шрифт 8x12 идеально вписывается в высоту ячейки 34 пикселя)
        ILI9486_DrawString(98, current_y - 2, "1024", &Font_8x12, 1, ILI9486_GREEN, ILI9486_BLUE);
        
        // Столбец 3: STAT
        ILI9486_DrawString(180, current_y, "0x01", &Font_5x8, 1, ILI9486_WHITE, ILI9486_BLUE);
        
        // Столбец 4: TIME
        ILI9486_DrawString(258, current_y - 2, "2026", &Font_8x12, 1, ILI9486_MAGENTA, ILI9486_BLUE);
    }
}

