// BME280 using the shared checked SPI transport.
#pragma once
#include "Bme280.h"
#include "../Bosch280Spi.h"
namespace onstep { namespace environment {
using Bme280Spi = Bosch280Spi<Bme280>;
} }
