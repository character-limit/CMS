class Component {
public:
    [[nodiscard]] StatusReport assessStatus() const;
private:
    [[nodiscard]] virtual Hours serviceInterval() const = 0;
    virtual void assessSpecific(StatusReport& report) const = 0;
};

StatusReport Component::assessStatus() const
{
    StatusReport report; //init report

    if (hoursSinceService_ >= serviceInterval())
    {
        report.raise(Status::MaintenanceRequired, "Hours Since Service of " + formatNumber(hoursSinceService_.count()) + " Hrs, Exceeds Service Interval of " + formatNumber(serviceInterval().count()) + " Hrs");
    }

    assessSpecific(report); //type specific checks
    return report;
}