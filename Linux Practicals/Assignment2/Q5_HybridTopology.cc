/*
 * ============================================================
 *  Topology:
 *
 *  [Star Segment]              [Bus Segment]
 *
 *   Spoke1 \                  /--- BusNode1
 *   Spoke2  --- [StarHub] ---P2P--- BusNode2  (Server/Sink)
 *   Spoke3 /      n0          n4--- BusNode3
 *                                   n5   n6
 *
 *  Star Hub (n0): centre of star, also P2P backbone entry
 *  Spoke Nodes (n1, n2, n3): UDP clients → send to Server
 *  P2P Backbone: 5 Mbps link between StarHub (n0) and Bus gateway (n4)
 *  Bus Nodes (n4, n5, n6): CSMA 100 Mbps segment
 *  Server = last bus node (n6): UDP Echo Server
 *
 *  IP Subnets:
 *   Spoke1-Hub : 10.1.1.0/24
 *   Spoke2-Hub : 10.1.2.0/24
 *   Spoke3-Hub : 10.1.3.0/24
 *   Hub-Gateway: 10.1.4.0/24   (P2P backbone)
 *   Bus segment: 10.1.5.0/24
 *
 *  HOW TO RUN:
 *    ./ns3 run scratch/Q5_HybridTopology
 *
 *  GENERATED FILES:
 *    hybrid_anim.xml           → Open in NetAnim
 *    hybrid_flow.xml           → Flow Monitor performance stats
 *    hybrid_trace-X-Y.pcap     → PCAP for each P2P link
 *    hybrid_bus-X-Y.pcap       → PCAP for the CSMA bus
 *
 *  NETANIM STEPS:
 *    1. cd ~/netanim  &&  ./NetAnim
 *    2. File → Open → hybrid_anim.xml
 *    3. Press Play to see packets traverse Star → Backbone → Bus
 *
 *  WIRESHARK STEPS:
 *    wireshark hybrid_trace-0-0.pcap
 * ============================================================
 */

#include "ns3/core-module.h"
#include "ns3/network-module.h"
#include "ns3/internet-module.h"
#include "ns3/point-to-point-module.h"
#include "ns3/csma-module.h"
#include "ns3/applications-module.h"
#include "ns3/ipv4-global-routing-helper.h"
#include "ns3/netanim-module.h"
#include "ns3/mobility-module.h"
#include "ns3/flow-monitor-module.h"
#include <cmath>

using namespace ns3;

NS_LOG_COMPONENT_DEFINE ("Q5_HybridTopology");

int main (int argc, char *argv[])
{
    bool verbose = true;
    uint32_t nSpokes   = 3;   // Number of star spoke nodes
    uint32_t nBusExtra = 2;   // Extra CSMA bus nodes beyond gateway

    CommandLine cmd (__FILE__);
    cmd.AddValue ("nSpokes",   "Number of spoke nodes in the star",    nSpokes);
    cmd.AddValue ("nBusExtra", "Number of extra bus nodes",            nBusExtra);
    cmd.AddValue ("verbose",   "Enable UDP echo logging",              verbose);
    cmd.Parse (argc, argv);

    if (verbose)
    {
        LogComponentEnable ("UdpEchoClientApplication", LOG_LEVEL_INFO);
        LogComponentEnable ("UdpEchoServerApplication", LOG_LEVEL_INFO);
    }

    // =========================================================
    // SECTION A: BUILD STAR SEGMENT
    // =========================================================

    // ---------------------------------------------------------
    // Step 1: Create Star Hub (n0) and Spoke nodes (n1..nSpokes)
    // ---------------------------------------------------------
    NodeContainer starHub;
    starHub.Create (1);                        // Node 0 = Hub

    NodeContainer spokeNodes;
    spokeNodes.Create (nSpokes);               // Nodes 1..nSpokes

    // ---------------------------------------------------------
    // Step 2: P2P links from each spoke to the hub
    //         DataRate: 5 Mbps, Delay: 2 ms
    // ---------------------------------------------------------
    PointToPointHelper p2pStar;
    p2pStar.SetDeviceAttribute  ("DataRate", StringValue ("5Mbps"));
    p2pStar.SetChannelAttribute ("Delay",    StringValue ("2ms"));

    // Install Internet stack on hub and all spokes first
    InternetStackHelper stack;
    stack.Install (starHub);
    stack.Install (spokeNodes);

    // Connect each spoke to the hub
    Ipv4AddressHelper address;
    std::vector<Ipv4InterfaceContainer> spokeInterfaces (nSpokes);

    for (uint32_t i = 0; i < nSpokes; ++i)
    {
        NodeContainer link (starHub.Get (0), spokeNodes.Get (i));
        NetDeviceContainer devs = p2pStar.Install (link);

        // Subnet: 10.1.1.0, 10.1.2.0, ... (one per spoke)
        std::ostringstream subnet;
        subnet << "10.1." << (i + 1) << ".0";
        address.SetBase (Ipv4Address (subnet.str ().c_str ()),
                         "255.255.255.0");
        spokeInterfaces[i] = address.Assign (devs);
    }

    // =========================================================
    // SECTION B: BUILD P2P BACKBONE (Hub → Bus Gateway)
    // =========================================================

    // ---------------------------------------------------------
    // Step 3: Create Bus Gateway node (this node bridges Star & Bus)
    // ---------------------------------------------------------
    NodeContainer busGateway;
    busGateway.Create (1);                     // This will be the CSMA bus head
    stack.Install (busGateway);

    // ---------------------------------------------------------
    // Step 4: P2P backbone link between Hub (n0) and Bus Gateway
    //         DataRate: 5 Mbps, Delay: 2 ms
    // ---------------------------------------------------------
    PointToPointHelper p2pBackbone;
    p2pBackbone.SetDeviceAttribute  ("DataRate", StringValue ("5Mbps"));
    p2pBackbone.SetChannelAttribute ("Delay",    StringValue ("2ms"));

    NodeContainer backboneLink (starHub.Get (0), busGateway.Get (0));
    NetDeviceContainer backboneDevs = p2pBackbone.Install (backboneLink);

    // Backbone subnet: 10.1.4.0/24
    address.SetBase ("10.1.4.0", "255.255.255.0");
    Ipv4InterfaceContainer backboneInterfaces =
        address.Assign (backboneDevs);

    // =========================================================
    // SECTION C: BUILD BUS SEGMENT
    // =========================================================

    // ---------------------------------------------------------
    // Step 5: Create extra bus nodes + combine with gateway
    //         CSMA bus: busGateway + nBusExtra extra nodes
    // ---------------------------------------------------------
    NodeContainer busExtraNodes;
    busExtraNodes.Create (nBusExtra);
    stack.Install (busExtraNodes);

    // The CSMA container includes gateway + extra nodes
    NodeContainer csmaAll;
    csmaAll.Add (busGateway.Get (0));
    csmaAll.Add (busExtraNodes);

    // ---------------------------------------------------------
    // Step 6: CSMA Bus channel
    //         DataRate: 100 Mbps, Delay: 6560 ns
    // ---------------------------------------------------------
    CsmaHelper csma;
    csma.SetChannelAttribute ("DataRate", StringValue ("100Mbps"));
    csma.SetChannelAttribute ("Delay",    TimeValue (NanoSeconds (6560)));

    NetDeviceContainer csmaDevices = csma.Install (csmaAll);

    // Bus subnet: 10.1.5.0/24
    address.SetBase ("10.1.5.0", "255.255.255.0");
    Ipv4InterfaceContainer csmaInterfaces =
        address.Assign (csmaDevices);

    // =========================================================
    // SECTION D: APPLICATIONS
    // =========================================================

    // ---------------------------------------------------------
    // Step 7: UDP Echo Server on LAST bus node
    //         Port 9, Starts t=1s, Stops t=10s
    // ---------------------------------------------------------
    uint32_t serverIdx = csmaAll.GetN () - 1;   // last node on bus
    UdpEchoServerHelper echoServer (9);
    ApplicationContainer serverApps =
        echoServer.Install (csmaAll.Get (serverIdx));
    serverApps.Start (Seconds (1.0));
    serverApps.Stop  (Seconds (10.0));

    // Server's IP on the bus segment
    Ipv4Address serverIp = csmaInterfaces.GetAddress (serverIdx);

    // ---------------------------------------------------------
    // Step 8: UDP Echo Clients on ALL spoke nodes
    //         Target: Server IP (bus), Port 9
    //         10 packets, 1 packet/second, 1024 bytes each
    // ---------------------------------------------------------
    UdpEchoClientHelper echoClient (serverIp, 9);
    echoClient.SetAttribute ("MaxPackets", UintegerValue (10));
    echoClient.SetAttribute ("Interval",   TimeValue (Seconds (1.0)));
    echoClient.SetAttribute ("PacketSize", UintegerValue (1024));

    ApplicationContainer clientApps;
    for (uint32_t i = 0; i < nSpokes; ++i)
    {
        clientApps.Add (echoClient.Install (spokeNodes.Get (i)));
    }
    clientApps.Start (Seconds (2.0));
    clientApps.Stop  (Seconds (10.0));

    // =========================================================
    // SECTION E: ROUTING, TRACING, ANIMATION
    // =========================================================

    // ---------------------------------------------------------
    // Step 9: Enable global routing (required for multi-segment)
    // ---------------------------------------------------------
    Ipv4GlobalRoutingHelper::PopulateRoutingTables ();

    // ---------------------------------------------------------
    // Step 10: PCAP tracing
    //   Star P2P links : hybrid_trace-X-Y.pcap
    //   Backbone P2P   : hybrid_trace-X-Y.pcap (same prefix)
    //   CSMA Bus       : hybrid_bus-X-Y.pcap
    // ---------------------------------------------------------
    p2pStar.EnablePcapAll     ("hybrid_trace");
    p2pBackbone.EnablePcapAll ("hybrid_trace");
    csma.EnablePcap           ("hybrid_bus", csmaDevices.Get (1), true);

    // ---------------------------------------------------------
    // Step 11: Flow Monitor installation
    // ---------------------------------------------------------
    Ptr<FlowMonitor> flowMonitor;
    FlowMonitorHelper flowHelper;
    flowMonitor = flowHelper.InstallAll ();

    // ---------------------------------------------------------
    // Step 12: NetAnim — place nodes at meaningful positions
    //
    //  Star spokes (circle on left):   x=20, radius=15
    //  Hub:                            x=35, y=50
    //  Backbone link:                  x=35 to x=55
    //  Bus nodes (line on right):      x=55..75, y=50
    // ---------------------------------------------------------
    MobilityHelper mobility;
    mobility.SetMobilityModel ("ns3::ConstantPositionMobilityModel");
    mobility.Install (starHub);
    mobility.Install (spokeNodes);
    mobility.Install (busGateway);
    mobility.Install (busExtraNodes);

    AnimationInterface anim ("hybrid_anim.xml");
    anim.EnablePacketMetadata (true);

    // Hub at (35, 50)
    anim.SetConstantPosition (starHub.Get (0), 35.0, 50.0);

    // Spokes in a circle of radius 15, centred at hub
    for (uint32_t i = 0; i < nSpokes; ++i)
    {
        double theta = 2.0 * M_PI * i / nSpokes;
        double x     = 35.0 + 15.0 * std::cos (theta);
        double y     = 50.0 + 15.0 * std::sin (theta);
        anim.SetConstantPosition (spokeNodes.Get (i), x, y);
    }

    // Bus Gateway (first bus node) at (55, 50)
    anim.SetConstantPosition (busGateway.Get (0), 55.0, 50.0);

    // Extra bus nodes to the right: (65,50), (75,50), ...
    for (uint32_t i = 0; i < nBusExtra; ++i)
    {
        anim.SetConstantPosition (
            busExtraNodes.Get (i),
            65.0 + i * 10.0,
            50.0);
    }

    // ---------------------------------------------------------
    // Step 13: Run simulation
    // ---------------------------------------------------------
    Simulator::Stop (Seconds (10.0));
    Simulator::Run ();

    // Serialize flow monitor output → hybrid_flow.xml
    flowMonitor->SerializeToXmlFile ("hybrid_flow.xml", true, true);

    Simulator::Destroy ();
    NS_LOG_INFO ("Done. Files: hybrid_anim.xml | hybrid_flow.xml | hybrid_trace-*.pcap | hybrid_bus-*.pcap");
    return 0;
}

/*
 * ============================================================
 *  PERFORMANCE ANALYSIS (Flow Monitor — hybrid_flow.xml)
 * ============================================================
 *
 *  Open hybrid_flow.xml in any text/xml viewer to read:
 *    <FlowStats>
 *      txPackets  → Total packets sent
 *      rxPackets  → Total packets received
 *      lostPackets→ Dropped / Lost packets
 *      delaySum   → Total one-way delay of all received packets
 *      throughput → rxBytes × 8 / simulationTime
 *
 *  Throughput (per flow) =
 *      (rxBytes × 8) / (timeLastRxPacket - timeFirstTxPacket)
 *
 *  Average Delay =
 *      delaySum / rxPackets
 *
 *  Packet Loss Rate =
 *      (txPackets - rxPackets) / txPackets × 100%
 *
 * ============================================================
 *  HYBRID TOPOLOGY CONCEPTS
 * ============================================================
 *
 *  A Hybrid topology combines two or more different topologies:
 *  • Here: Star (spoke nodes around a hub) + Bus (CSMA segment)
 *  • Connected via a P2P Backbone link
 *
 *  Advantages:
 *  → Scalable — add nodes to either segment independently
 *  → Fault tolerant — if one segment fails, others still work
 *  → Flexible bandwidth — different speeds per segment
 *  → Realistic — resembles modern enterprise/campus networks
 * ============================================================
 */
