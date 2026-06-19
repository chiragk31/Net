/*
 * ============================================================
 *  Topology (default 5 nodes — full mesh):
 *
 *      Every node is directly connected to every other node
 *      with a P2P link (5 nodes → 10 P2P links).
 *
 *      n1 ─── n2
 *      │ ╲   ╱ │
 *      │  n0   │
 *      │ ╱   ╲ │
 *      n4 ─── n3
 *
 *  Node 0 = UDP Sink (receives all traffic)
 *  Nodes 1..4 = OnOff UDP senders to Node 0
 *
 *  HOW TO RUN:
 *    ./ns3 run scratch/Q4_MeshTopology
 *    ./ns3 run "scratch/Q4_MeshTopology --nNodes=6"
 *
 *  GENERATED FILES:
 *    mesh_anim.xml           → Open in NetAnim for visualization
 *    mesh_flow.xml           → Flow Monitor performance stats
 *    mesh_trace-X-Y.pcap     → PCAP per P2P link endpoint
 *
 *  NETANIM STEPS:
 *    1. cd ~/netanim  &&  ./NetAnim
 *    2. File → Open → mesh_anim.xml
 *    3. Press Play
 *
 *  WIRESHARK STEPS:
 *    wireshark mesh_trace-0-0.pcap
 * ============================================================
 */

#include "ns3/core-module.h"
#include "ns3/network-module.h"
#include "ns3/netanim-module.h"
#include "ns3/internet-module.h"
#include "ns3/point-to-point-module.h"
#include "ns3/applications-module.h"
#include "ns3/flow-monitor-module.h"
#include <cmath>

using namespace ns3;

NS_LOG_COMPONENT_DEFINE ("Q4_MeshTopology");

int main (int argc, char *argv[])
{
    // Default packet size and data rate for OnOff apps
    Config::SetDefault ("ns3::OnOffApplication::PacketSize",
                        UintegerValue (137));
    Config::SetDefault ("ns3::OnOffApplication::DataRate",
                        StringValue ("14kb/s"));

    // Default: 5 nodes in the full mesh
    uint32_t nNodes = 5;

    CommandLine cmd (__FILE__);
    cmd.AddValue ("nNodes", "Number of nodes in the full mesh", nNodes);
    cmd.Parse (argc, argv);

    // ---------------------------------------------------------
    // Step 1: Create all nodes
    // ---------------------------------------------------------
    NodeContainer nodes;
    nodes.Create (nNodes);

    // ---------------------------------------------------------
    // Step 2: Configure P2P link attributes
    //         DataRate: 5 Mbps, Delay: 2 ms
    // ---------------------------------------------------------
    PointToPointHelper pointToPoint;
    pointToPoint.SetDeviceAttribute  ("DataRate", StringValue ("5Mbps"));
    pointToPoint.SetChannelAttribute ("Delay",    StringValue ("2ms"));

    // ---------------------------------------------------------
    // Step 3: Install Internet stack on all nodes
    // ---------------------------------------------------------
    InternetStackHelper internet;
    internet.Install (nodes);

    // ---------------------------------------------------------
    // Step 4: Create FULL MESH connections
    //         Every node i connects to every node j (i < j)
    //         Each link gets a unique /24 subnet: 10.1.X.0
    // ---------------------------------------------------------
    Ipv4AddressHelper address;
    int subnet = 1;

    for (uint32_t i = 0; i < nNodes; ++i)
    {
        for (uint32_t j = i + 1; j < nNodes; ++j)
        {
            NodeContainer pair (nodes.Get (i), nodes.Get (j));
            NetDeviceContainer devices = pointToPoint.Install (pair);

            // Unique subnet for each P2P link
            std::ostringstream subnetAddr;
            subnetAddr << "10.1." << subnet++ << ".0";
            address.SetBase (
                Ipv4Address (subnetAddr.str ().c_str ()),
                "255.255.255.0");
            address.Assign (devices);
        }
    }

    // ---------------------------------------------------------
    // Step 5: UDP Packet Sink on Node 0 (receives all traffic)
    //         Port 9, Starts t=1s, Stops t=10s
    // ---------------------------------------------------------
    uint16_t port = 9;
    PacketSinkHelper sinkHelper (
        "ns3::UdpSocketFactory",
        InetSocketAddress (Ipv4Address::GetAny (), port));
    ApplicationContainer sinkApp = sinkHelper.Install (nodes.Get (0));
    sinkApp.Start (Seconds (1.0));
    sinkApp.Stop  (Seconds (10.0));

    // ---------------------------------------------------------
    // Step 6: Get Node 0's first interface IP as destination
    //         (Node 0 has multiple IPs in a mesh)
    // ---------------------------------------------------------
    Ptr<Ipv4> ipv4    = nodes.Get (0)->GetObject<Ipv4> ();
    Ipv4Address destAddr = ipv4->GetAddress (1, 0).GetLocal ();

    // ---------------------------------------------------------
    // Step 7: OnOff UDP clients on all other nodes → send to n0
    //         Rate: 10 kb/s, Starts t=2s, Stops t=10s
    // ---------------------------------------------------------
    OnOffHelper onOff (
        "ns3::UdpSocketFactory",
        Address (InetSocketAddress (destAddr, port)));
    onOff.SetConstantRate (DataRate ("10kb/s"));

    for (uint32_t i = 1; i < nNodes; ++i)
    {
        ApplicationContainer clientApp = onOff.Install (nodes.Get (i));
        clientApp.Start (Seconds (2.0));
        clientApp.Stop  (Seconds (10.0));
    }

    // ---------------------------------------------------------
    // Step 8: Enable global routing (essential for mesh paths)
    // ---------------------------------------------------------
    Ipv4GlobalRoutingHelper::PopulateRoutingTables ();

    // ---------------------------------------------------------
    // Step 9: PCAP tracing on all P2P devices
    //         Output: mesh_trace-X-Y.pcap
    // ---------------------------------------------------------
    pointToPoint.EnablePcapAll ("mesh_trace");

    // ---------------------------------------------------------
    // Step 10: Flow Monitor installation
    // ---------------------------------------------------------
    Ptr<FlowMonitor> flowMonitor;
    FlowMonitorHelper flowHelper;
    flowMonitor = flowHelper.InstallAll ();

    // ---------------------------------------------------------
    // Step 11: NetAnim — arrange nodes in a circle
    // ---------------------------------------------------------
    AnimationInterface anim ("mesh_anim.xml");
    anim.EnablePacketMetadata (true);

    double radius  = 30.0;
    double centerX = 50.0;
    double centerY = 50.0;

    for (uint32_t i = 0; i < nNodes; ++i)
    {
        double theta = 2.0 * M_PI * i / nNodes;
        double x     = centerX + radius * std::cos (theta);
        double y     = centerY + radius * std::sin (theta);
        anim.SetConstantPosition (nodes.Get (i), x, y);
    }

    // ---------------------------------------------------------
    // Step 12: Run simulation
    // ---------------------------------------------------------
    Simulator::Stop (Seconds (10.0));
    Simulator::Run ();

    // Serialize flow monitor output → mesh_flow.xml
    flowMonitor->SerializeToXmlFile ("mesh_flow.xml", true, true);

    Simulator::Destroy ();
    NS_LOG_INFO ("Done. Check mesh_anim.xml, mesh_flow.xml, mesh_trace-*.pcap");
    return 0;
}
