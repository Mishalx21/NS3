#include "rtt_improved-estimator.h"
#include "ns3/log.h"
#include "ns3/double.h"
#include <cmath>

namespace ns3 {

NS_LOG_COMPONENT_DEFINE ("RttBase");
NS_OBJECT_ENSURE_REGISTERED (RttBase);

TypeId
RttBase::GetTypeId (void)
{
  static TypeId tid = TypeId ("ns3::RttBase")
    .SetParent<RttEstimator> ()
    .SetGroupName ("Internet")
    .AddConstructor<RttBase> ()
    .AddAttribute ("Alpha0",
                   "Initial gain used in estimating the RTT",
                   DoubleValue (0.125),
                   MakeDoubleAccessor (&RttBase::m_alpha0),
                   MakeDoubleChecker<double> (0, 1))
    .AddAttribute ("Beta0",
                   "Initial gain used in estimating the RTT variation",
                   DoubleValue (0.25),
                   MakeDoubleAccessor (&RttBase::m_beta0),
                   MakeDoubleChecker<double> (0, 1));
  return tid;
}

RttBase::RttBase ()
{
  NS_LOG_FUNCTION (this);
  m_hasLastRtt = false;
}

RttBase::RttBase (const RttBase& c)
  : RttEstimator (c),
    m_alpha0 (c.m_alpha0),
    m_beta0 (c.m_beta0),
    m_lastRtt (c.m_lastRtt),
    m_hasLastRtt (c.m_hasLastRtt)
{
  NS_LOG_FUNCTION (this);
}

RttBase::~RttBase ()
{
  NS_LOG_FUNCTION (this);
}

void
RttBase::Measurement (Time m)
{
  NS_LOG_FUNCTION (this << m);

  if (m_nSamples)
  {
    double k = 0.0;
    if (m_hasLastRtt)
    {
      double curr = m.GetSeconds ();
      double prev = m_lastRtt.GetSeconds ();
      if (prev > 0)
      {
        k = (curr - prev) / prev;
      }
      if (k > 1.0)
      {
        k = 1.0;
      }
    }

    double alphaDynamic = m_alpha0 * (1 + k);
    double betaDynamic  = m_beta0 * (1 - k);


    Time err (m - m_estimatedRtt);
    double gErr = err.ToDouble (Time::S) * alphaDynamic;
    m_estimatedRtt += Time::FromDouble (gErr, Time::S);


    Time difference = Abs (err) - m_estimatedVariation;
    m_estimatedVariation += difference * betaDynamic;
  }
  else
  {
   
    m_estimatedRtt = m;
    m_estimatedVariation = m / 2;
    NS_LOG_DEBUG ("(first sample) m_estimatedVariation += " << m);
  }

  m_lastRtt = m;
  m_hasLastRtt = true;
  m_nSamples++;
}

Ptr<RttEstimator>
RttBase::Copy () const
{
  NS_LOG_FUNCTION (this);
  return CopyObject<RttBase> (this);
}

void
RttBase::Reset ()
{
  NS_LOG_FUNCTION (this);
  RttEstimator::Reset ();
  m_hasLastRtt = false;
}

}
