#ifndef RTT_MODIFIED_ESTIMATOR_H
#define RTT_MODIFIED_ESTIMATOR_H

#include "rtt-estimator.h"

#include <cstdint>
#include <deque>
#include <string>

namespace ns3
{


class RttModifiedEstimator : public RttEstimator
{
  public:
    static TypeId GetTypeId();

    RttModifiedEstimator();
    RttModifiedEstimator(const RttModifiedEstimator& r);
    ~RttModifiedEstimator() override;

    void Measurement(Time m) override;
    Ptr<RttEstimator> Copy() const override;
    void Reset() override;

  private:
    double ComputeContextPercentile() const;
    Time ComputeContextGuard() const;
    Time ComputeQuantileFromWindow(double p) const;

    static std::string NormalizeToken(const std::string& token);
    static bool ContainsToken(const std::string& haystack, const std::string& needle);

    std::deque<Time> m_rttWindow;

    uint32_t m_windowLength;
    double m_basePercentile;
    Time m_baseGuard;

    std::string m_networkType;
    std::string m_queueHint;
    std::string m_appType;
    uint32_t m_hopCount;
    uint64_t m_flowSizeBytes;
};

}

#endif 
