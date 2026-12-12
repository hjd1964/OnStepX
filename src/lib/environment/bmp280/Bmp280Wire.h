// BMP280 using the shared checked I2C transport.
#pragma once
#include "Bmp280.h"
#include "../Bosch280Wire.h"
namespace onstep { namespace environment {
using Bmp280Wire = Bosch280Wire<Bmp280>;
} }
