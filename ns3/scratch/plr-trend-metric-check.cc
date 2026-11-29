// Exercise the production link-cost code with timestamped, deterministic probes.
#include "ns3/aodv-neighbor-etx.h"
#include "ns3/core-module.h"
#include <cmath>
#include <iostream>

using namespace ns3;
using namespace ns3::aodv;

namespace {
NeighborEtx original, trend, highWeight;
const Ipv4Address fading ("10.0.0.1"), steady ("10.0.0.2"), improving ("10.0.0.3");
unsigned int failures = 0;

void Sample (uint8_t stamp, double a, double b, double c)
{
  for (NeighborEtx *metric : {&original, &trend, &highWeight})
    {
      metric->UpdateNeighborEtx (fading, stamp, a);
      metric->UpdateNeighborEtx (steady, stamp, b);
      metric->UpdateNeighborEtx (improving, stamp, c);
    }
}

void Check (const char *label, Ipv4Address neighbor, unsigned int delta)
{
  unsigned int base = original.GetEtxForNeighbor (neighbor);
  unsigned int cost = trend.GetEtxForNeighbor (neighbor);
  unsigned int expected = std::min (255u, base + delta);
  std::cout << label << ',' << base << ',' << cost << ',' << expected << std::endl;
  failures += cost != expected;
}

void CheckSaturation ()
{
  unsigned int encoded = highWeight.GetEtxForNeighbor (fading);
  std::cout << "saturation," << unsigned (original.GetEtxForNeighbor (fading))
            << ',' << encoded << ",255" << std::endl;
  failures += encoded != 255;
}
}

int main ()
{
  for (NeighborEtx *metric : {&original, &trend, &highWeight})
    {
      metric->SetCoeficients (0.005, 60);
    }
  trend.ConfigureTrend (8, Seconds (2.5));
  highWeight.ConfigureTrend (255, Seconds (2.5));
  std::cout << "case,base,observed,expected" << std::endl;
  // Use eligible bitmap slots 2..8 with the receiver's slot fixed at 0.
  Sample (2, -55, -60, -65);
  Check ("one-sample", fading, 0);
  Simulator::Schedule (Seconds (1), &Sample, 3, -56.5, -60.0, -63.5);
  Simulator::Schedule (Seconds (1), &Check, "two-samples", fading, 0);
  Simulator::Schedule (Seconds (1), &Sample, 3, -56.5, -60.0, -63.5);
  Simulator::Schedule (Seconds (1), &Check, "same-instant-duplicate", fading, 0);
  Simulator::Schedule (Seconds (2), &Sample, 4, -58.0, -60.0, -62.0);
  Simulator::Schedule (Seconds (2), &Check, "half-scale-decline", fading, 4);
  Simulator::Schedule (Seconds (2), &Check, "steady-neighbor", steady, 0);
  Simulator::Schedule (Seconds (2), &Check, "improving-neighbor", improving, 0);
  Simulator::Schedule (Seconds (3), &Sample, 5, -70.0, -60.0, -60.0);
  Simulator::Schedule (Seconds (3), &Check, "capped-decline", fading, 8);
  Simulator::Schedule (Seconds (3), &CheckSaturation);
  Simulator::Schedule (Seconds (4), &Sample, 6, -69.0, -60.0, -58.0);
  Simulator::Schedule (Seconds (4), &Check, "latest-probe-recovery", fading, 0);
  Simulator::Schedule (Seconds (5), &Sample, 7, -78.0, -60.0, -56.0);
  Simulator::Schedule (Seconds (5), &Check, "decline-before-gap", fading, 8);
  Simulator::Schedule (Seconds (8), &Check, "stale-history", fading, 0);
  Simulator::Schedule (Seconds (8), &Sample, 8, -89.0, -60.0, -54.0);
  Simulator::Schedule (Seconds (8), &Check, "first-after-gap", fading, 0);
  Simulator::Run ();
  Simulator::Destroy ();
  return failures ? 1 : 0;
}
