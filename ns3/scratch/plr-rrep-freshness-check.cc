/* CMP625: controlled diagnostic of upstream RREP freshness.
 * The destination addresses are synthetic; only ns-3 simulated packets
 * are used. No routing-protocol implementation files are modified.
 */
#include "ns3/core-module.h"
#include "ns3/network-module.h"
#include "ns3/internet-module.h"
#include "ns3/mobility-module.h"
#include "ns3/wifi-module.h"
#include "ns3/wave-module.h"
#include "ns3/aodv-module.h"
#include <fstream>
#include <iostream>

using namespace ns3;

namespace {
const Ipv4Address LEFT ("10.2.0.1");
const Ipv4Address ORIGIN ("10.2.0.2");
const Ipv4Address RIGHT ("10.2.0.3");
const uint16_t RREP_PORT = 654;
const uint32_t INITIAL_SEQ = 10;
const uint8_t INITIAL_COST = 100;

struct TestCase
{
  const char *name;
  Ipv4Address dst;
  uint32_t secondSeq;
  uint8_t secondCost;
  bool rxFirst;
  bool rxSecond;
  Ipv4Address before;
  Ipv4Address after;
};

TestCase cases[] = {
  {"stale", Ipv4Address ("10.2.0.90"), 8, 0, false, false, Ipv4Address (), Ipv4Address ()},
  {"equal", Ipv4Address ("10.2.0.91"), 10, 0, false, false, Ipv4Address (), Ipv4Address ()},
  {"newer", Ipv4Address ("10.2.0.92"), 12, 180, false, false, Ipv4Address (), Ipv4Address ()}
};

// Verify both synthetic RREPs reached the recipient's IPv4 receive path.
void RxTrace (Ptr<const Packet> packet, Ptr<Ipv4>, uint32_t)
{
  Ptr<Packet> copy = packet->Copy ();
  Ipv4Header ip;
  copy->RemoveHeader (ip);
  if (ip.GetProtocol () != 17 || ip.GetDestination () != ORIGIN || copy->GetSize () < 8)
    {
      return;
    }
  UdpHeader udp;
  copy->RemoveHeader (udp);
  if (udp.GetDestinationPort () != RREP_PORT || copy->GetSize () < 1)
    {
      return;
    }
  aodv::TypeHeader type (aodv::AODVTYPE_RREQ);
  copy->RemoveHeader (type);
  if (!type.IsValid () || type.Get () != aodv::AODVTYPE_RREP)
    {
      return;
    }
  aodv::RrepHeader rrep;
  if (copy->GetSize () < rrep.GetSerializedSize ())
    {
      return;
    }
  copy->RemoveHeader (rrep);
  if (rrep.GetOrigin () != ORIGIN)
    {
      return;
    }
  for (auto &c : cases)
    {
      if (rrep.GetDst () != c.dst)
        {
          continue;
        }
      if (ip.GetSource () == LEFT && rrep.GetDstSeqno () == INITIAL_SEQ &&
          rrep.GetEtx () == INITIAL_COST)
        {
          c.rxFirst = true;
        }
      if (ip.GetSource () == RIGHT && rrep.GetDstSeqno () == c.secondSeq &&
          rrep.GetEtx () == c.secondCost)
        {
          c.rxSecond = true;
        }
    }
}

Ptr<Socket> MakeSocket (Ptr<Node> node, Ipv4Address local)
{
  Ptr<Socket> socket = Socket::CreateSocket (node, UdpSocketFactory::GetTypeId ());
  NS_ABORT_MSG_IF (socket->Bind (InetSocketAddress (local, 0)) != 0, "UDP bind failed");
  return socket;
}

void SendRrep (Ptr<Socket> socket, Ipv4Address dst, uint32_t seq, uint8_t cost)
{
  aodv::RrepHeader rrep (0, 1, dst, seq, ORIGIN, Seconds (30), cost);
  Ptr<Packet> packet = Create<Packet> ();
  packet->AddHeader (rrep);
  packet->AddHeader (aodv::TypeHeader (aodv::AODVTYPE_RREP));
  const int sent = socket->SendTo (packet, 0, InetSocketAddress (ORIGIN, RREP_PORT));
  NS_ABORT_MSG_IF (sent != static_cast<int> (packet->GetSize ()), "Synthetic RREP send failed");
}

void Snapshot (Ptr<aodv::RoutingProtocol> routing,
               Ptr<OutputStreamWrapper> stream, bool after)
{
  for (auto &c : cases)
    {
      Ipv4Header ip;
      ip.SetSource (ORIGIN);
      ip.SetDestination (c.dst);
      ip.SetProtocol (17);
      Socket::SocketErrno error = Socket::ERROR_NOTERROR;
      Ptr<Ipv4Route> route = routing->RouteOutput (Create<Packet> (), ip, 0, error);
      Ipv4Address gateway ("0.0.0.0");
      if (route && error == Socket::ERROR_NOTERROR)
        {
          gateway = route->GetGateway ();
        }
      if (after)
        {
          c.after = gateway;
        }
      else
        {
          c.before = gateway;
        }
    }
  routing->PrintRoutingTable (stream);
}
} // namespace

int main ()
{
  RngSeedManager::SetSeed (1);
  RngSeedManager::SetRun (1);
  NodeContainer nodes;
  nodes.Create (3);

  MobilityHelper mobility;
  Ptr<ListPositionAllocator> positions = CreateObject<ListPositionAllocator> ();
  positions->Add (Vector (0.0, 0.0, 0.0));
  positions->Add (Vector (100.0, 0.0, 0.0));
  positions->Add (Vector (200.0, 0.0, 0.0));
  mobility.SetPositionAllocator (positions);
  mobility.SetMobilityModel ("ns3::ConstantPositionMobilityModel");
  mobility.Install (nodes);

  YansWifiChannelHelper channel;
  channel.SetPropagationDelay ("ns3::ConstantSpeedPropagationDelayModel");
  channel.AddPropagationLoss ("ns3::RangePropagationLossModel", "MaxRange", DoubleValue (110.0));
  channel.AddPropagationLoss ("ns3::LogDistancePropagationLossModel",
                              "Exponent", DoubleValue (2.0),
                              "ReferenceLoss", DoubleValue (47.86));
  YansWifiPhyHelper phy = YansWifiPhyHelper::Default ();
  phy.SetChannel (channel.Create ());
  phy.Set ("TxPowerStart", DoubleValue (20.0));
  phy.Set ("TxPowerEnd", DoubleValue (20.0));
  phy.Set ("RxGain", DoubleValue (0.0));
  NqosWaveMacHelper mac = NqosWaveMacHelper::Default ();
  Wifi80211pHelper wifi = Wifi80211pHelper::Default ();
  wifi.SetRemoteStationManager ("ns3::ConstantRateWifiManager",
                                "DataMode", StringValue ("OfdmRate6MbpsBW10MHz"),
                                "ControlMode", StringValue ("OfdmRate6MbpsBW10MHz"));
  NetDeviceContainer devices = wifi.Install (phy, mac, nodes);

  AodvHelper aodv;
  aodv.Set ("EnableHello", BooleanValue (false));
  aodv.Set ("EnableEtx", BooleanValue (true));
  aodv.Set ("Alpha", DoubleValue (0.005));
  aodv.Set ("Beta", DoubleValue (60.0));
  aodv.Set ("TrendWeight", DoubleValue (0.0));
  InternetStackHelper internet;
  internet.SetRoutingHelper (aodv);
  internet.Install (nodes);
  Ipv4AddressHelper address;
  address.SetBase ("10.2.0.0", "255.255.255.0");
  address.Assign (devices);

  Ptr<aodv::RoutingProtocol> routing = DynamicCast<aodv::RoutingProtocol> (
      nodes.Get (1)->GetObject<Ipv4> ()->GetRoutingProtocol ());
  NS_ABORT_MSG_IF (!routing, "Expected PLR AODV routing");
  NS_ABORT_MSG_IF (!nodes.Get (1)->GetObject<Ipv4L3Protocol> ()->TraceConnectWithoutContext (
      "Rx", MakeCallback (&RxTrace)), "Cannot connect IPv4 Rx trace");

  Ptr<Socket> leftSocket = MakeSocket (nodes.Get (0), LEFT);
  Ptr<Socket> rightSocket = MakeSocket (nodes.Get (2), RIGHT);
  AsciiTraceHelper ascii;
  Ptr<OutputStreamWrapper> table = ascii.CreateFileStream ("routing-tables.txt");

  // Allow probes to establish neighbor costs. All first RREPs use LEFT;
  // then send controlled candidate RREPs from RIGHT.
  for (unsigned i = 0; i < sizeof (cases) / sizeof (cases[0]); ++i)
    {
      Simulator::Schedule (Seconds (15.0 + 0.3 * i), &SendRrep,
                           leftSocket, cases[i].dst, INITIAL_SEQ, INITIAL_COST);
      Simulator::Schedule (Seconds (17.0 + 0.3 * i), &SendRrep,
                           rightSocket, cases[i].dst, cases[i].secondSeq, cases[i].secondCost);
    }
  Simulator::Schedule (Seconds (16.5), &Snapshot, routing, table, false);
  Simulator::Schedule (Seconds (18.5), &Snapshot, routing, table, true);
  Simulator::Stop (Seconds (19.0));
  Simulator::Run ();

  const bool controls = cases[0].rxFirst && cases[0].rxSecond &&
      cases[1].rxFirst && cases[1].rxSecond && cases[2].rxFirst && cases[2].rxSecond &&
      cases[0].before == LEFT && cases[1].before == LEFT && cases[2].before == LEFT &&
      cases[1].after == RIGHT && cases[2].after == RIGHT;

  std::ofstream summary ("summary.csv");
  summary << "case,initial_sequence,second_sequence,initial_advertised_cost,second_advertised_cost,"
             "first_received,second_received,gateway_before,gateway_after,expected_gateway\n";
  for (auto &c : cases)
    {
      summary << c.name << ',' << INITIAL_SEQ << ',' << c.secondSeq << ','
              << unsigned (INITIAL_COST) << ',' << unsigned (c.secondCost) << ','
              << c.rxFirst << ',' << c.rxSecond << ',' << c.before << ',' << c.after << ','
              << (c.secondSeq < INITIAL_SEQ ? LEFT : RIGHT) << '\n';
    }
  const bool determinate = controls && (cases[0].after == LEFT || cases[0].after == RIGHT);
  const char *outcome = !determinate ? "INCONCLUSIVE" :
      (cases[0].after == RIGHT ? "STALE_RREP_ACCEPTED" : "STALE_RREP_REJECTED");
  std::cout << "RESULT: " << outcome << std::endl;
  std::ofstream result ("outcome.txt");
  result << outcome << '\n';
  Simulator::Destroy ();
  // Exit 0 means the diagnostic produced a determinate result, NOT that
  // rejecting stale RREPs passed. The explicit outcome states the behavior.
  return determinate ? 0 : 2;
}
