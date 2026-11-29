#include "Range.h"

#include <cmath>
#include <stdexcept>

#include "Format.h"

void Range::validate(const double value, const std::string& name, const std::string& units) const
{
    if(!(std::isfinite(value) && value >= min_ && value <= max_))
    {
        throw std::out_of_range(name + " Must Be a Finite Number Between " + formatNumber(min_) + " " + units + " and " + formatNumber(max_) + " " + units);
    }
}