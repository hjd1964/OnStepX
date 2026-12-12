// BME280 using the shared checked I2C transport.
#pragma once
#include "Bme280.h"
#include "../Bosch280Wire.h"
namespace onstep { namespace environment {
using Bme280Wire = Bosch280Wire<Bme280>;
} }
