// Functional route-choice experiment on two controlled, bidirectional paths.
#include "ns3/aodv-module.h"
#include "ns3/applications-module.h"
#include "ns3/core-module.h"
#include "ns3/internet-module.h"
#include "ns3/mobility-module.h"
#include "ns3/wave-module.h"
#include "ns3/wifi-module.h"
#include <fstream>

using namespace ns3;

namespace {
const uint16_t port = 9000;
uint32_t forwarded[2] = {};
std::ofstream trace;

void Forward (unsigned int relay, const Ipv4Header &ip, Ptr<const Packet> packet, uint32_t)
{
  if (ip.GetProtocol () != 17 || ip.GetDestination () != Ipv4Address ("10.3.0.4") ||
      ip.GetSource () != Ipv4Address ("10.3.0.1"))
    {
      return;
    }
  UdpHeader udp;
  Ptr<Packet> copy = packet->Copy ();
  copy->RemoveHeader (udp);
  if (udp.GetDestinationPort () == port)
    {
      SeqTsHeader seq;
      copy->PeekHeader (seq);
      ++forwarded[relay - 1];
      trace << seq.GetSeq () << ',' << relay << ',' << Simulator::Now ().GetNanoSeconds () << '\n';
    }
}

void SetPathLoss (Ptr<MatrixPropagationLossModel> matrix, NodeContainer nodes,
                  unsigned int relay, double loss)
{
  Ptr<MobilityModel> middle = nodes.Get (relay)->GetObject<MobilityModel> ();
  matrix->SetLoss (nodes.Get (0)->GetObject<MobilityModel> (), middle, loss);
  matrix->SetLoss (middle, nodes.Get (3)->GetObject<MobilityModel> (), loss);
}
}

int main (int argc, char **argv)
{
  CommandLine cmd;
  cmd.Parse (argc, argv);
  RngSeedManager::SetSeed (1);
  RngSeedManager::SetRun (1);
  NodeContainer nodes;
  nodes.Create (4); // source, fading relay, steady relay, destination
  MobilityHelper mobility;
  mobility.SetMobilityModel ("ns3::ConstantPositionMobilityModel");
  mobility.Install (nodes);
  Ptr<MatrixPropagationLossModel> matrix = CreateObject<MatrixPropagationLossModel> ();
  matrix->SetDefaultLoss (300.0);
  SetPathLoss (matrix, nodes, 1, 57.0);
  SetPathLoss (matrix, nodes, 2, 90.0);
  for (unsigned int second = 10; second <= 17; ++second)
    {
      Simulator::Schedule (Seconds (second - 0.1), &SetPathLoss, matrix, nodes, 1,
                           57.0 + 3.0 * (second - 9));
    }
  Ptr<YansWifiChannel> channel = CreateObject<YansWifiChannel> ();
  channel->SetPropagationLossModel (matrix);
  channel->SetPropagationDelayModel (CreateObject<ConstantSpeedPropagationDelayModel> ());
  YansWifiPhyHelper phy = YansWifiPhyHelper::Default ();
  phy.SetChannel (channel);
  phy.Set ("TxPowerStart", DoubleValue (20));
  phy.Set ("TxPowerEnd", DoubleValue (20));
  phy.Set ("RxGain", DoubleValue (0));
  Wifi80211pHelper wifi = Wifi80211pHelper::Default ();
  wifi.SetRemoteStationManager ("ns3::ConstantRateWifiManager",
                                "DataMode", StringValue ("OfdmRate6MbpsBW10MHz"),
                                "ControlMode", StringValue ("OfdmRate6MbpsBW10MHz"));
  NetDeviceContainer devices = wifi.Install (phy, NqosWaveMacHelper::Default (), nodes);
  AodvHelper routing;
  routing.Set ("EnableHello", BooleanValue (false));
  routing.Set ("EnableEtx", BooleanValue (true));
  routing.Set ("DestinationOnly", BooleanValue (true));
  routing.Set ("Alpha", DoubleValue (0.005));
  routing.Set ("Beta", DoubleValue (60));
  InternetStackHelper internet;
  internet.SetRoutingHelper (routing);
  internet.Install (nodes);
  Ipv4AddressHelper address;
  address.SetBase ("10.3.0.0", "255.255.255.0");
  auto interfaces = address.Assign (devices);
  trace.open ("forwarding.csv");
  NS_ABORT_MSG_IF (!trace, "Cannot create forwarding trace");
  trace << "udp_sequence,relay_node,time_ns\n";
  for (unsigned int relay = 1; relay <= 2; ++relay)
    {
      bool connected = nodes.Get (relay)->GetObject<Ipv4L3Protocol> ()->TraceConnectWithoutContext (
          "UnicastForward", MakeBoundCallback (&Forward, relay));
      NS_ABORT_MSG_IF (!connected, "Cannot trace relay data");
    }
  ApplicationContainer server = UdpServerHelper (port).Install (nodes.Get (3));
  server.Start (Seconds (0));
  UdpClientHelper client (interfaces.GetAddress (3), port);
  client.SetAttribute ("MaxPackets", UintegerValue (8));
  client.SetAttribute ("Interval", TimeValue (MilliSeconds (200)));
  client.SetAttribute ("PacketSize", UintegerValue (64));
  ApplicationContainer traffic = client.Install (nodes.Get (0));
  traffic.Start (Seconds (15.5));
  Simulator::Stop (Seconds (20));
  Simulator::Run ();
  uint64_t received = DynamicCast<UdpServer> (server.Get (0))->GetReceived ();
  std::cout << "sent,received,fading_forwards,steady_forwards\n8," << received << ','
            << forwarded[0] << ',' << forwarded[1] << std::endl;
  Simulator::Destroy ();
  return received == 8 && forwarded[0] + forwarded[1] == 8 ? 0 : 1;
}
