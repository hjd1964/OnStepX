// BMP280 using the shared checked SPI transport.
#pragma once
#include "Bmp280.h"
#include "../Bosch280Spi.h"
namespace onstep { namespace environment {
using Bmp280Spi = Bosch280Spi<Bmp280>;
} }
