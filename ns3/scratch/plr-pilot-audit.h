#ifndef PLR_PILOT_AUDIT_H
#define PLR_PILOT_AUDIT_H
#include <fstream>
#include "ns3/aodv-module.h"
#include "ns3/mobility-module.h"
#include "ns3/internet-module.h"
#include "ns3/stats-header.h"

namespace ns3 {
struct PilotAudit
{
  std::ofstream positions, flows, controls, data;
  std::ofstream packets;

  void PacketEvent (Ptr<const Packet> packet, int64_t sink)
  {
    StatsHeader h;
    packet->PeekHeader (h);
    packets << Simulator::Now ().GetNanoSeconds () << ',' << h.GetNodeId () << ','
            << h.GetApplicationId () << ',' << h.GetSeq () << ',' << sink << ','
            << h.GetTs ().GetNanoSeconds () << '\n';
  }

  void Sent (Ptr<const Packet> p) { PacketEvent (p, -1); }
  void Received (Ptr<const Packet> p, uint32_t node, uint32_t, Address) { PacketEvent (p, node); }

  // One row per IPv4 control send, including repeated RREQs. Exclude loopback.
  void ControlSend (Ptr<const Packet> packet, Ptr<Ipv4> ipv4, uint32_t interface)
  {
    if (interface == 0) return;
    Ptr<Packet> copy = packet->Copy ();
    Ipv4Header ip;
    copy->RemoveHeader (ip);
    if (ip.GetProtocol () != 17 || ip.GetFragmentOffset () != 0) return;
    UdpHeader udp;
    copy->RemoveHeader (udp);
    if (udp.GetDestinationPort () == 80)
      {
        data << Simulator::Now ().GetNanoSeconds () << ',' << ipv4->GetObject<Node> ()->GetId ()
             << ',' << ip.GetSource () << ',' << ip.GetDestination () << ','
             << ip.GetIdentification () << ',' << unsigned (ip.GetTtl ()) << '\n';
      }
    if (udp.GetDestinationPort () != 654 || !copy->GetSize ()) return;
    aodv::TypeHeader type;
    copy->RemoveHeader (type);
    NS_ABORT_MSG_IF (!type.IsValid (), "Unexpected AODV control type");
    controls << Simulator::Now ().GetNanoSeconds () << ',' << ipv4->GetObject<Node> ()->GetId ()
             << ',' << ip.GetSource () << ',' << ip.GetDestination () << ',' << type << ',';
    if (type.Get () == aodv::AODVTYPE_RREQ)
      {
        aodv::RreqHeader request;
        copy->RemoveHeader (request);
        controls << request.GetOrigin () << ',' << request.GetId () << ',' << unsigned (request.GetHopCount ());
      }
    else
      {
        controls << ",,";
      }
    controls << ',' << ip.GetPayloadSize () - udp.GetSerializedSize () << '\n';
  }

  void RecordPositions (NodeContainer nodes)
  {
    for (uint32_t i = 0; i < nodes.GetN (); ++i)
      {
        Ptr<Node> node = nodes.Get (i);
        Vector p = node->GetObject<MobilityModel> ()->GetPosition ();
        positions << Simulator::Now ().GetNanoSeconds () << ',' << i << ',' << node->GetId ()
                  << ',' << p.x << ',' << p.y << ',' << p.z << '\n';
      }
  }

  void Start (NodeContainer nodes, Time stop)
  {
    positions.open ("positions.csv");
    flows.open ("flows.csv");
    controls.open ("control-ip.csv");
    data.open ("data-ip.csv");
    packets.open ("application.csv");
    NS_ABORT_MSG_IF (!packets, "Cannot create packet log");
    packets << "time_ns,source,app,seq,sink,created_ns\n";
    NS_ABORT_MSG_IF (!positions || !flows || !controls || !data, "Cannot create pilot outputs");
    positions.precision (17);
    positions << "time_ns,trace_index,node,x_m,y_m,z_m\n";
    flows << "source,sink,source_ip,sink_ip,start_ns,stop_ns,rate,packet_bytes\n";
    controls << "time_ns,node,source_ip,destination_ip,type,origin,rreq_id,hops,payload_bytes\n";
    data << "time_ns,node,source_ip,destination_ip,ip_id,ttl\n";
    for (uint32_t i = 0; i < nodes.GetN (); ++i)
      {
        Ptr<Ipv4L3Protocol> ip = nodes.Get (i)->GetObject<Ipv4L3Protocol> ();
        NS_ABORT_MSG_IF (!ip->TraceConnectWithoutContext ("Tx", MakeCallback (&PilotAudit::ControlSend, this)),
                         "Missing IPv4 Tx");
      }
    for (Time t = Seconds (0); t < stop; t += Seconds (1))
      {
        Simulator::Schedule (t, &PilotAudit::RecordPositions, this, nodes);
      }
    Simulator::Schedule (stop, &PilotAudit::RecordPositions, this, nodes);
  }
};
} // namespace ns3
#endif
