#include "energicore/voltage_sensor.hpp"

#include <cmath>
#include <stdexcept>

namespace energicore
{

VoltageSensor::VoltageSensor(double nominal_voltage_v, double deviation_v, std::uint32_t seed)
    : nominal_voltage_v_{nominal_voltage_v}, deviation_v_{deviation_v}, generator_{seed},
      distribution_{0.0, 1.0}
{
    const bool valid_configuration = std::isfinite(nominal_voltage_v_) &&
                                     std::isfinite(deviation_v_) && nominal_voltage_v_ > 0.0 &&
                                     deviation_v_ >= 0.0 && deviation_v_ <= nominal_voltage_v_ &&
                                     std::isfinite(nominal_voltage_v_ + deviation_v_);

    if (!valid_configuration)
    {
        throw std::invalid_argument("Invalid voltage sensor configuration.");
    }

    distribution_ = std::uniform_real_distribution<double>(nominal_voltage_v_ - deviation_v_,
                                                           nominal_voltage_v_ + deviation_v_);
}

double VoltageSensor::readVoltage()
{
    if (deviation_v_ == 0.0)
    {
        return nominal_voltage_v_;
    }

    return distribution_(generator_);
}

double VoltageSensor::getNominalVoltage() const noexcept
{
    return nominal_voltage_v_;
}

double VoltageSensor::getDeviation() const noexcept
{
    return deviation_v_;
}

} // namespace energicore
