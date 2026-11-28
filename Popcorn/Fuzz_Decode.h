#pragma once
#include <cstddef>
#include <cstdint>

// Ограничение на размер входных данных для фаззинга.
// Типичный BMP-файл — несколько КБ; 16 МБ — безопасный потолок.
static constexpr size_t kMaxFuzzInputBytes = 16 * 1024 * 1024;

// Коды ошибок, возвращаемые фаззинг-обёрткой.
// Код 0 = успех, != 0 = отказ декодирования (фаззер продолжает).
enum BmpFuzzDecodeResult : int {
    kFuzzOk = 0,
    kFuzzNullPointer = 1,
    kFuzzTooLarge = 2,
    kFuzzBadHeader = 3,  // нет "BM" или не BMP
    kFuzzBadSize = 4,  // size в header не совпадает с len
    kFuzzDecodeFailed = 5,  // внутренняя ошибка декодера
};

// Возврат 0 = успех, != 0 = отказ (фаззер продолжает).
// Не бросает исключений.
int BmpFuzzDecode(const unsigned char* data, size_t len);

