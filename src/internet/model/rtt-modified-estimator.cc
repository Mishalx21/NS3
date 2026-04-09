#include "rtt-modified-estimator.h"

#include "ns3/double.h"
#include "ns3/log.h"
#include "ns3/string.h"
#include "ns3/uinteger.h"

#include <algorithm>
#include <cmath>
#include <vector>

namespace ns3
{

NS_LOG_COMPONENT_DEFINE("RttModifiedEstimator");
NS_OBJECT_ENSURE_REGISTERED(RttModifiedEstimator);

TypeId
RttModifiedEstimator::GetTypeId()
{
    static TypeId tid =
        TypeId("ns3::RttModifiedEstimator")
            .SetParent<RttEstimator>()
            .SetGroupName("Internet")
            .AddConstructor<RttModifiedEstimator>()
            .AddAttribute("WindowLength",
                          "Sliding window size used for quantile estimation.",
                          UintegerValue(32),
                          MakeUintegerAccessor(&RttModifiedEstimator::m_windowLength),
                          MakeUintegerChecker<uint32_t>(1))
            .AddAttribute("BaseRiskPercentile",
                          "Base risk percentile p(c_t) before context adjustments.",
                          DoubleValue(0.95),
                          MakeDoubleAccessor(&RttModifiedEstimator::m_basePercentile),
                          MakeDoubleChecker<double>(0.50, 0.999))
            .AddAttribute("BaseGuard",
                          "Base guard Delta(c_t) added to quantile estimate.",
                          TimeValue(MilliSeconds(0)),
                          MakeTimeAccessor(&RttModifiedEstimator::m_baseGuard),
                          MakeTimeChecker())
            .AddAttribute("ContextNetworkType",
                          "Context network type (e.g., wired, wifi, cellular).",
                          StringValue("wired"),
                          MakeStringAccessor(&RttModifiedEstimator::m_networkType),
                          MakeStringChecker())
            .AddAttribute("ContextQueueHint",
                          "Context queue hint (e.g., normal, congested, full).",
                          StringValue("normal"),
                          MakeStringAccessor(&RttModifiedEstimator::m_queueHint),
                          MakeStringChecker())
            .AddAttribute("ContextAppType",
                          "Context application type (e.g., bulk, interactive, gaming).",
                          StringValue("bulk"),
                          MakeStringAccessor(&RttModifiedEstimator::m_appType),
                          MakeStringChecker())
            .AddAttribute("ContextHopCount",
                          "Context hop count hint.",
                          UintegerValue(4),
                          MakeUintegerAccessor(&RttModifiedEstimator::m_hopCount),
                          MakeUintegerChecker<uint32_t>(1))
            .AddAttribute("ContextFlowSizeBytes",
                          "Context flow size hint in bytes.",
                          UintegerValue(1024 * 1024),
                          MakeUintegerAccessor(&RttModifiedEstimator::m_flowSizeBytes),
                          MakeUintegerChecker<uint64_t>(1));
    return tid;
}

RttModifiedEstimator::RttModifiedEstimator()
    : m_windowLength(32),
      m_basePercentile(0.95),
      m_baseGuard(MilliSeconds(0)),
      m_networkType("wired"),
      m_queueHint("normal"),
      m_appType("bulk"),
      m_hopCount(4),
      m_flowSizeBytes(1024 * 1024)
{
    NS_LOG_FUNCTION(this);
}

RttModifiedEstimator::RttModifiedEstimator(const RttModifiedEstimator& r)
    : RttEstimator(r),
      m_rttWindow(r.m_rttWindow),
      m_windowLength(r.m_windowLength),
      m_basePercentile(r.m_basePercentile),
      m_baseGuard(r.m_baseGuard),
      m_networkType(r.m_networkType),
      m_queueHint(r.m_queueHint),
      m_appType(r.m_appType),
      m_hopCount(r.m_hopCount),
      m_flowSizeBytes(r.m_flowSizeBytes)
{
    NS_LOG_FUNCTION(this);
}

RttModifiedEstimator::~RttModifiedEstimator()
{
    NS_LOG_FUNCTION(this);
}

std::string
RttModifiedEstimator::NormalizeToken(const std::string& token)
{
    std::string normalized = token;
    std::transform(normalized.begin(), normalized.end(), normalized.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });
    return normalized;
}

bool
RttModifiedEstimator::ContainsToken(const std::string& haystack, const std::string& needle)
{
    return haystack.find(needle) != std::string::npos;
}

double
RttModifiedEstimator::ComputeContextPercentile() const
{
    double p = m_basePercentile;

    const std::string net = NormalizeToken(m_networkType);
    const std::string queue = NormalizeToken(m_queueHint);
    const std::string app = NormalizeToken(m_appType);

    if (ContainsToken(net, "wifi") || ContainsToken(net, "wireless"))
    {
        p += 0.02;
    }
    else if (ContainsToken(net, "cell") || ContainsToken(net, "lte") ||
             ContainsToken(net, "5g"))
    {
        p += 0.03;
    }

    if (ContainsToken(queue, "congest") || ContainsToken(queue, "full") ||
        ContainsToken(queue, "bloated"))
    {
        p += 0.02;
    }

    if (ContainsToken(app, "interactive") || ContainsToken(app, "voice") ||
        ContainsToken(app, "gaming"))
    {
        p += 0.02;
    }
    else if (ContainsToken(app, "bulk") || ContainsToken(app, "file"))
    {
        p -= 0.01;
    }

    if (m_hopCount > 8)
    {
        p += 0.01;
    }
    else if (m_hopCount <= 2)
    {
        p -= 0.005;
    }

    if (m_flowSizeBytes < 64 * 1024 && ContainsToken(app, "interactive"))
    {
        p += 0.01;
    }

    return std::clamp(p, 0.50, 0.999);
}

Time
RttModifiedEstimator::ComputeContextGuard() const
{
    Time guard = m_baseGuard;

    const std::string net = NormalizeToken(m_networkType);
    const std::string queue = NormalizeToken(m_queueHint);
    const std::string app = NormalizeToken(m_appType);

    if (ContainsToken(net, "wifi") || ContainsToken(net, "wireless"))
    {
        guard += MilliSeconds(1);
    }
    else if (ContainsToken(net, "cell") || ContainsToken(net, "lte") ||
             ContainsToken(net, "5g"))
    {
        guard += MilliSeconds(3);
    }

    if (ContainsToken(queue, "congest") || ContainsToken(queue, "full") ||
        ContainsToken(queue, "bloated"))
    {
        guard += MilliSeconds(2);
    }

    if (ContainsToken(app, "interactive") || ContainsToken(app, "gaming"))
    {
        guard += MilliSeconds(1);
    }

    if (m_hopCount > 8)
    {
        guard += MicroSeconds(250 * (m_hopCount - 8));
    }

    return guard;
}

Time
RttModifiedEstimator::ComputeQuantileFromWindow(double p) const
{
    if (m_rttWindow.empty())
    {
        return m_estimatedRtt;
    }

    std::vector<int64_t> ticks;
    ticks.reserve(m_rttWindow.size());
    for (const auto& sample : m_rttWindow)
    {
        ticks.push_back(sample.GetInteger());
    }

    size_t rank = static_cast<size_t>(std::ceil(p * static_cast<double>(ticks.size())));
    rank = std::max<size_t>(1, rank) - 1;
    rank = std::min(rank, ticks.size() - 1);

    std::nth_element(ticks.begin(), ticks.begin() + rank, ticks.end());
    return Time::From(ticks[rank]);
}

void
RttModifiedEstimator::Measurement(Time m)
{
    NS_LOG_FUNCTION(this << m);

    if (m.IsZero() || m.IsNegative())
    {
        return;
    }

    m_rttWindow.push_back(m);
    while (m_rttWindow.size() > m_windowLength)
    {
        m_rttWindow.pop_front();
    }

    const double effectivePercentile = ComputeContextPercentile();
    const Time guard = ComputeContextGuard();
    const Time quantileEstimate = ComputeQuantileFromWindow(effectivePercentile);

    m_estimatedRtt = quantileEstimate + guard;

    Time absErr = Abs(m - m_estimatedRtt);
    if (m_nSamples == 0)
    {
        m_estimatedVariation = (absErr.IsZero()) ? (m / 2) : absErr;
    }
    else
    {
        m_estimatedVariation = (m_estimatedVariation * 3 + absErr) / 4;
    }

    m_nSamples++;
}

Ptr<RttEstimator>
RttModifiedEstimator::Copy() const
{
    NS_LOG_FUNCTION(this);
    return CopyObject<RttModifiedEstimator>(this);
}

void
RttModifiedEstimator::Reset()
{
    NS_LOG_FUNCTION(this);
    RttEstimator::Reset();
    m_rttWindow.clear();
}

} 
