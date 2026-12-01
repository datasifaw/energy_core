#include "energicore/current_sensor.hpp"

#include <cmath>
#include <limits>
#include <stdexcept>

namespace energicore
{

CurrentSensor::CurrentSensor(double nominal_current_a, double deviation_a, std::uint32_t seed)
    : nominal_current_a_{nominal_current_a}, deviation_a_{deviation_a}, generator_{seed},
      distribution_{0.0, 1.0}
{
    const bool valid_configuration = std::isfinite(nominal_current_a_) &&
                                     std::isfinite(deviation_a_) && nominal_current_a_ >= 0.0 &&
                                     deviation_a_ >= 0.0 && deviation_a_ <= nominal_current_a_ &&
                                     deviation_a_ <= std::numeric_limits<double>::max() / 2.0 &&
                                     std::isfinite(nominal_current_a_ + deviation_a_);

    if (!valid_configuration)
    {
        throw std::invalid_argument("Invalid current sensor configuration.");
    }

    if (deviation_a_ > 0.0)
    {
        distribution_ = std::uniform_real_distribution<double>(nominal_current_a_ - deviation_a_,
                                                               nominal_current_a_ + deviation_a_);
    }
}

double CurrentSensor::readCurrent()
{
    if (deviation_a_ == 0.0)
    {
        return nominal_current_a_;
    }

    return distribution_(generator_);
}

double CurrentSensor::getNominalCurrent() const noexcept
{
    return nominal_current_a_;
}

double CurrentSensor::getDeviation() const noexcept
{
    return deviation_a_;
}

} // namespace energicore
