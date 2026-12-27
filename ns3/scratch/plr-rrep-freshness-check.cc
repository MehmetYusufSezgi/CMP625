/* CMP625: controlled diagnostic of upstream RREP freshness.
 * The destination addresses are synthetic; only ns-3 simulated packets
 * are used. The optional edge tests share the same topology.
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

void SendOffer (Ptr<Socket> socket, Ipv4Address dst, uint32_t seq, uint8_t cost, bool shortLife, bool ack)
{
  aodv::RrepHeader rrep (0, 1, dst, seq, ORIGIN, Seconds (shortLife ? 1 : 30), cost);
  rrep.SetAckRequired (ack);
  Ptr<Packet> packet = Create<Packet> ();
  packet->AddHeader (rrep);
  packet->AddHeader (aodv::TypeHeader (aodv::AODVTYPE_RREP));
  const int sent = socket->SendTo (packet, 0, InetSocketAddress (ORIGIN, RREP_PORT));
  NS_ABORT_MSG_IF (sent != static_cast<int> (packet->GetSize ()), "Synthetic RREP send failed");
}

void SendRrep (Ptr<Socket> socket, Ipv4Address dst, uint32_t seq, uint8_t cost)
{
  SendOffer (socket, dst, seq, cost, false, false);
}

const Ipv4Address SEARCH ("10.2.0.93");
unsigned acks = 0;
unsigned sends = 0;
bool requestedTen = false;

void ControlTx (Ptr<const Packet> packet)
{
  Ptr<Packet> copy = packet->Copy ();
  aodv::TypeHeader type;
  copy->RemoveHeader (type);
  if (type.Get () == aodv::AODVTYPE_RREP_ACK)
    {
      ++acks;
    }
  if (type.Get () == aodv::AODVTYPE_RREQ)
    {
      aodv::RreqHeader request;
      copy->RemoveHeader (request);
      if (request.GetDst () == SEARCH && !request.GetUnknownSeqno () && request.GetDstSeqno () == 10)
        {
          requestedTen = true;
        }
    }
}

void DataTx (Ptr<const Packet> packet, Ptr<Ipv4>, uint32_t interface)
{
  Ipv4Header ip;
  packet->PeekHeader (ip);
  if (interface != 0 && ip.GetDestination () == SEARCH)
    {
      ++sends;
    }
}

Ipv4Address Gateway (Ptr<aodv::RoutingProtocol> routing, Ipv4Address dst)
{
  Ipv4Header ip;
  ip.SetSource (ORIGIN);
  ip.SetDestination (dst);
  ip.SetProtocol (17);
  Socket::SocketErrno error = Socket::ERROR_NOTERROR;
  Ptr<Ipv4Route> route = routing->RouteOutput (Create<Packet> (), ip, 0, error);
  return route && error == Socket::ERROR_NOTERROR ? route->GetGateway () : Ipv4Address ("0.0.0.0");
}

bool initial = false, wrapped = false, held = false;

void CheckGateway (Ptr<aodv::RoutingProtocol> routing, Ipv4Address dst, Ipv4Address expected, bool *ok)
{
  *ok = Gateway (routing, dst) == expected;
}

void StartSearch (Ptr<Socket> source)
{
  NS_ABORT_MSG_IF (source->SendTo (Create<Packet> (32), 0, InetSocketAddress (SEARCH, 9000)) != 32,
                   "Cannot start search");
}

void CheckSearch (Ptr<aodv::RoutingProtocol> routing, Ptr<OutputStreamWrapper> table, bool after)
{
  routing->PrintRoutingTable (table);
  if (after)
    {
      held = requestedTen && sends == 0 && acks == 2;
    }
}

int RunEdges (Ptr<aodv::RoutingProtocol> routing, Ptr<Node> node, Ptr<Socket> left,
              Ptr<Socket> right, Ptr<OutputStreamWrapper> table)
{
  NS_ABORT_MSG_IF (!routing->TraceConnectWithoutContext ("Tx", MakeCallback (&ControlTx)),
                   "Cannot connect control trace");
  NS_ABORT_MSG_IF (!node->GetObject<Ipv4L3Protocol> ()->TraceConnectWithoutContext (
      "Tx", MakeCallback (&DataTx)), "Cannot connect data trace");
  Ptr<Socket> source = MakeSocket (node, ORIGIN);
  const Ipv4Address wrap ("10.2.0.94");
  Simulator::Schedule (Seconds (15), &SendOffer, left, SEARCH, 10, 100, true, false);
  Simulator::Schedule (Seconds (15.2), &SendRrep, left, wrap, UINT32_MAX, 0);
  Simulator::Schedule (Seconds (15.4), &CheckGateway, routing, wrap, LEFT, &initial);
  Simulator::Schedule (Seconds (15.6), &SendRrep, right, wrap, 0, 180);
  Simulator::Schedule (Seconds (15.8), &CheckGateway, routing, wrap, RIGHT, &wrapped);
  Simulator::Schedule (Seconds (16), &SendOffer, left, wrap, UINT32_MAX, 0, false, true);
  // A real queued datagram starts discovery after the one-second route expires.
  Simulator::Schedule (Seconds (17), &StartSearch, source);
  Simulator::Schedule (Seconds (17.04), &CheckSearch, routing, table, false);
  Simulator::Schedule (Seconds (17.05), &SendOffer, right, SEARCH, 8, 0, false, true);
  Simulator::Schedule (Seconds (17.15), &CheckSearch, routing, table, true);
  Simulator::Schedule (Seconds (17.2), &SendRrep, left, SEARCH, 12, 180);
  Simulator::Stop (Seconds (17.4));
  Simulator::Run ();
  routing->PrintRoutingTable (table);
  const bool wrapOk = initial && wrapped && Gateway (routing, wrap) == RIGHT;
  const bool released = sends == 1 && Gateway (routing, SEARCH) == LEFT;
  std::cout << "wrap_ok,requested_ten,acks,held_until_fresh,data_sends,released\n"
            << wrapOk << ',' << requestedTen << ',' << acks << ',' << held << ','
            << sends << ',' << released << std::endl;
  Simulator::Destroy ();
  return wrapOk && held && released ? 0 : 1;
}

void Snapshot (Ptr<aodv::RoutingProtocol> routing,
               Ptr<OutputStreamWrapper> stream, bool after)
{
  for (auto &c : cases)
    {
      Ipv4Address gateway = Gateway (routing, c.dst);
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

int main (int argc, char **argv)
{
  bool edges = false;
  CommandLine cmd;
  cmd.AddValue ("edges", "Check wraparound, acknowledgments and queued discovery", edges);
  cmd.Parse (argc, argv);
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
  if (edges)
    {
      // Neither synthetic advertiser has a downstream route. Stop the test
      // datagram at the chosen next hop so a subsequent RERR cannot erase
      // the gateway before the final RouteOutput observation.
      for (unsigned i : {0u, 2u})
        {
          Ptr<Ipv4> ip = nodes.Get (i)->GetObject<Ipv4> ();
          ip->SetForwarding (ip->GetInterfaceForDevice (devices.Get (i)), false);
        }
      return RunEdges (routing, nodes.Get (1), leftSocket, rightSocket, table);
    }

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
