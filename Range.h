#pragma once

#include <string>

class Range
{
public:
    constexpr Range(const double min, const double max) : min_(min), max_(max)
    {

    }

    [[nodiscard]] constexpr double getMin() const
    {
        return min_;
    }
    [[nodiscard]] constexpr double getMax() const
    {
        return max_;
    }

    void validate(double value, const std::string& name, const std::string& units) const;

private:
    double min_;
    double max_;
};