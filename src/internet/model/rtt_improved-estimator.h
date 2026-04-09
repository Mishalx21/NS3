#ifndef RTT_BASE_H
#define RTT_BASE_H

#include "rtt-estimator.h"

namespace ns3 {


class RttBase : public RttEstimator
{
public:

  static TypeId GetTypeId (void);

  RttBase ();
  RttBase (const RttBase& r);
  ~RttBase () override;

  void Measurement (Time m) override;

  Ptr<RttEstimator> Copy () const override;

  void Reset () override;

private:
  double m_alpha0;
  double m_beta0;
  Time m_lastRtt;
  bool m_hasLastRtt;
};

}

#endif
