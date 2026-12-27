/* -*- Mode:C++; c-file-style:"gnu"; indent-tabs-mode:nil; -*- */
/*
 * Copyright (c) 2019 University of Belgrade, Faculty of Traffic and Transport Engineering
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation;
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 *
 * Authors: Nenad Jevtic <n.jevtic@sf.bg.ac.rs>, <nen.jevtc@gmail.com>
 *          Marija Malnar <m.malnar@sf.bg.ac.rs>
 */
 
#include "aodv-neighbor-etx.h"
#include "ns3/log.h"
#include "ns3/simulator.h"
#include <algorithm>
#include <cmath>
#include <stdint.h>

namespace ns3
{
  
NS_LOG_COMPONENT_DEFINE ("AodvNeighborEtx");

namespace aodv
{

NeighborEtx::NeighborEtx () : m_lppTimeStamp (0) 
{
  m_a = 0.05;
  m_b = 60.0;
}

// ETX time stamp has 12 different values: 0, 1, 2, ..., 11, 0, 1, ...
// The values of time stamp changes cyclicly but 2 values are not included
// in etx (lpp count): current and next (since this is the oldest value and must be
// cleared to prepare for the next cycle)
uint8_t
NeighborEtx::CalculateNextLppTimeStamp (uint8_t currTimeStamp)
{
  uint8_t nextTimeStamp = currTimeStamp + 1;
  if (nextTimeStamp > 11)
    {
      nextTimeStamp = 0;
    }
  return nextTimeStamp;
}

void
NeighborEtx::GotoNextLppTimeStamp ()
{
  m_lppTimeStamp = CalculateNextLppTimeStamp (m_lppTimeStamp);
}

// ETX time stamp has 12 different values: 0, 1, 2, ..., 11, 0, 1, ...
// but 2 values are not included in etx (lpp count):
// 1. current time stamp, because of jitter introduced in sending lpp packets some nodes 
//    where transmitted lpp before this node and some nodes will transmit lpp after, 
//    so lpp packet count would not be fair (nodes that have transmitted lpp before
//    would be having higher lpp count by 1)
// 2. next time stamp, which is the oldest time stamp and will be cleared to prepare for
//    the next cycle, so it should not be included in calculation of current lpp count.

uint8_t 
NeighborEtx::Lpp10bMapToCnt (uint16_t lpp10bMap) const
{
  uint8_t lpp = 0;
  for (int j=0; j<12; ++j)
    {
      if ((j!=m_lppTimeStamp) && 
          (j!=CalculateNextLppTimeStamp(m_lppTimeStamp))) // bug fixed thanks to Oscar Bautista
        {
          lpp += (lpp10bMap & ((uint16_t)0x0001 << j)) ? 1 : 0;
        }
    }
  return lpp;
}

// This function prepare for the next time stamp.
// It is called by RoutingProtocol::SendLpp () every second ie. when the LPP packet is sent.
// The oldest (next, 12th) field is necessary for synchronization. Since delivery of LPPs
// is not guaranteed we have to clear oldest field when we send next LPP packet and this field
// is not used in calculation of ETX.
void
NeighborEtx::GotoNextTimeStampAndClearOldest ()
{
  GotoNextLppTimeStamp (); // go to  next time stamp which becomes current time stamp
  // Clear oldest time stamp lpp count values, this is next time stamp compared to current
  //NS_LOG_UNCOND ("ETX: " << Simulator::Now ().GetSeconds () << ", " << (uint16_t)m_lppTimeStamp << ", " << (uint16_t)(~((uint16_t)0x0001 << CalculateNextLppTimeStamp (m_lppTimeStamp))));
  for (std::map<Ipv4Address, Etx>::iterator i = m_neighborEtx.begin (); i != m_neighborEtx.end (); )
    {
      Etx etx = i->second;
      uint16_t lppMyCnt10bMap = etx.m_lppMyCnt10bMap;
      // Delete oldest time stamp lpp count (this is next time stamp compared to current)
      // Only lower 12 bits are used
      lppMyCnt10bMap &= (uint16_t)(~((uint16_t)0x0001 << CalculateNextLppTimeStamp (m_lppTimeStamp)) & (uint16_t)0x0FFF);
      etx.m_lppMyCnt10bMap = lppMyCnt10bMap;
      i->second = etx;
      // Clear former neighbors from the list.
      // These nodes are recognized based on m_lppMyCnt10bMap value.
      // If this value is 0, then this node did not receive any LPP from former neighbor node (entry for iterator i),
      // so it is obvious that neighbor node i is no longer a neighbor and should be deleted from
      // the list to release memory.
      if ((i->second.m_lppMyCnt10bMap & (uint16_t)0x0FFF) == 0) // not neighbors any more (no LPPs received lately)
        {
          i = m_neighborEtx.erase (i);
        }
      else // still neighbors, so just continue...
        {
          i++;
        }
    }
}

// This function is called by RoutingProtocol::RecvLpp when LPP packet is received
bool 
NeighborEtx::UpdateNeighborEtx (Ipv4Address addr, uint8_t lppTimeStamp, double power)
{
  Etx &entry = m_neighborEtx[addr];
  entry.m_lppMyCnt10bMap |= (uint16_t)0x0001 << lppTimeStamp;
  entry.m_rxPower = power;
  if (m_trendWeight > 0)
    {
      RecordPower (entry, power);
    }
  return true;
}

void
NeighborEtx::ConfigureTrend (double weight, Time maxGap)
{
  m_trendWeight = weight;
  m_maxGap = maxGap;
}

void
NeighborEtx::RecordPower (Etx &entry, double power)
{
  const Time now = Simulator::Now ();
  if (entry.sampleCount > 0)
    {
      const Time gap = now - entry.samples[entry.sampleCount - 1].time;
      if (gap.IsZero ())
        {
          return; // Multiple receptions at one instant do not supply a slope.
        }
      if (gap > m_maxGap)
        {
          entry.sampleCount = 0;
        }
    }
  if (entry.sampleCount == entry.samples.size ())
    {
      std::move (entry.samples.begin () + 1, entry.samples.end (), entry.samples.begin ());
      --entry.sampleCount;
    }
  entry.samples[entry.sampleCount++] = {now, power};
}

double
NeighborEtx::TrendPenalty (const Etx &entry) const
{
  if (entry.sampleCount < entry.samples.size ())
    {
      return 0;
    }
  const auto &first = entry.samples.front ();
  const auto &previous = entry.samples[1];
  const auto &last = entry.samples.back ();
  if (Simulator::Now () - last.time > m_maxGap || last.power >= previous.power)
    {
      return 0;
    }
  // Three-sample average decline, normalized by the prototype scale of 3 dB/s.
  const double decline = (first.power - last.power) / (last.time - first.time).GetSeconds ();
  return std::min (1.0, std::max (0.0, decline / 3.0));
}

uint8_t
NeighborEtx::CalculateBinaryShiftedEtx (const Etx &etxStruct) const
{
  uint8_t etx = EtxMaxValue ();
  if (Lpp10bMapToCnt (etxStruct.m_lppMyCnt10bMap)!=0)
    {
      double x;
      if (etxStruct.m_rxPower <= -100)
      {
        x = 100.0;
      }
      else if (etxStruct.m_rxPower >= 0)
      {
        x = 0.0;
      }
      else
      {
        x = std::abs (etxStruct.m_rxPower);
      }
      double etxd = std::round (m_b * std::log10 (10.0 / (double)Lpp10bMapToCnt (etxStruct.m_lppMyCnt10bMap) * (1.0+m_a*x) ));
      // Optional observation only. No sample history is read at weight zero.
      NS_LOG_INFO ("PLR_BASE," << etxd << "," << (m_trendWeight > 0 && TrendPenalty (etxStruct) > 0));
      if (m_trendWeight > 0)
        {
          etxd += std::round (m_trendWeight * TrendPenalty (etxStruct));
        }
      if (etxd < EtxMaxValue ())
        {
          etx = (uint8_t) etxd;
        }
    }
  NS_LOG_INFO ("PLR_LINK," << unsigned (etx));
  return etx;
}

uint8_t
NeighborEtx::GetEtxForNeighbor (Ipv4Address addr) const
{
  uint8_t etx;
  std::map<Ipv4Address, Etx>::const_iterator i = m_neighborEtx.find (addr);
  if (i == m_neighborEtx.end ())
    {
      // No address, ETX -> oo (ETX max value)
      NS_LOG_INFO ("PLR_LINK," << unsigned (EtxMaxValue ()));
      etx = EtxMaxValue ();
      return etx;
    }
  else
    {
      // Address found, calculate and return current ETX value
      return CalculateBinaryShiftedEtx (i->second);
    }
}

} // namespace aodv
} // namespace ns3
