/*
 * ============================================================
 *  Topology:
 *
 *                10.1.1.0
 *   n0 ----[P2P 5Mbps/2ms]---- n1
 *                               |
 *                          (CSMA Bus 100Mbps)
 *                      n1 --- n2 --- n3 --- n4
 *                                          (Server)
 *                LAN 10.1.2.0
 *
 *  HOW TO RUN:
 *    ./ns3 run scratch/Q2_BusTopology
 *
 *  GENERATED FILES:
 *    bus_anim.xml          → Open in NetAnim for visualization
 *    bus_flow.xml          → Flow Monitor performance stats
 *    bus_trace-0-0.pcap    → P2P Node 0 (Client) traffic
 *    bus_trace-1-0.pcap    → P2P Node 1 traffic
 *    bus_trace-1-0.pcap    → CSMA Node 1 traffic (promiscuous)
 *
 *  NETANIM STEPS:
 *    1. cd ~/netanim  &&  ./NetAnim
 *    2. File → Open → select bus_anim.xml
 *    3. Press Play
 *
 *  WIRESHARK STEPS:
 *    wireshark bus_trace-0-0.pcap
 * ============================================================
 */

#include "ns3/core-module.h"
#include "ns3/network-module.h"
#include "ns3/csma-module.h"
#include "ns3/internet-module.h"
#include "ns3/point-to-point-module.h"
#include "ns3/applications-module.h"
#include "ns3/ipv4-global-routing-helper.h"
#include "ns3/netanim-module.h"
#include "ns3/mobility-module.h"
#include "ns3/flow-monitor.h"
#include "ns3/flow-monitor-helper.h"

using namespace ns3;

NS_LOG_COMPONENT_DEFINE ("Q2_BusTopology");

int main (int argc, char *argv[])
{
    bool verbose  = true;
    uint32_t nCsma = 3;    // Number of extra CSMA (bus) nodes

    CommandLine cmd (__FILE__);
    cmd.AddValue ("nCsma",   "Number of extra CSMA nodes", nCsma);
    cmd.AddValue ("verbose", "Enable UDP echo logging",    verbose);
    cmd.Parse (argc, argv);

    if (verbose)
    {
        LogComponentEnable ("UdpEchoClientApplication", LOG_LEVEL_INFO);
        LogComponentEnable ("UdpEchoServerApplication", LOG_LEVEL_INFO);
    }

    // At least 1 CSMA node required
    nCsma = nCsma == 0 ? 1 : nCsma;

    // ---------------------------------------------------------
    // Step 1: Create P2P nodes (n0 and n1)
    //         n1 also serves as the CSMA bus entry point
    // ---------------------------------------------------------
    NodeContainer p2pNodes;
    p2pNodes.Create (2);

    // CSMA bus nodes: n1 (shared with P2P) + nCsma new nodes
    NodeContainer csmaNodes;
    csmaNodes.Add (p2pNodes.Get (1));
    csmaNodes.Create (nCsma);

    // ---------------------------------------------------------
    // Step 2: Create P2P link between n0 and n1
    // ---------------------------------------------------------
    PointToPointHelper pointToPoint;
    pointToPoint.SetDeviceAttribute ("DataRate", StringValue ("5Mbps"));
    pointToPoint.SetChannelAttribute ("Delay",   StringValue ("2ms"));

    NetDeviceContainer p2pDevices;
    p2pDevices = pointToPoint.Install (p2pNodes);

    // ---------------------------------------------------------
    // Step 3: Create CSMA (Bus) channel connecting n1..n4
    //         DataRate: 100 Mbps, Delay: 6560 ns
    // ---------------------------------------------------------
    CsmaHelper csma;
    csma.SetChannelAttribute ("DataRate", StringValue ("100Mbps"));
    csma.SetChannelAttribute ("Delay",    TimeValue (NanoSeconds (6560)));

    NetDeviceContainer csmaDevices;
    csmaDevices = csma.Install (csmaNodes);

    // ---------------------------------------------------------
    // Step 4: Install Internet stack
    //         n0 gets stack from p2pNodes, csmaNodes get theirs
    // ---------------------------------------------------------
    InternetStackHelper stack;
    stack.Install (p2pNodes.Get (0));
    stack.Install (csmaNodes);

    // ---------------------------------------------------------
    // Step 5: Assign IP addresses
    //         P2P  subnet: 10.1.1.0/24
    //         CSMA subnet: 10.1.2.0/24
    // ---------------------------------------------------------
    Ipv4AddressHelper address;

    address.SetBase ("10.1.1.0", "255.255.255.0");
    Ipv4InterfaceContainer p2pInterfaces;
    p2pInterfaces = address.Assign (p2pDevices);

    address.SetBase ("10.1.2.0", "255.255.255.0");
    Ipv4InterfaceContainer csmaInterfaces;
    csmaInterfaces = address.Assign (csmaDevices);

    // ---------------------------------------------------------
    // Step 6: UDP Echo Server on last CSMA node (nCsma index)
    //         Port 9, Starts t=1s, Stops t=10s
    // ---------------------------------------------------------
    UdpEchoServerHelper echoServer (9);
    ApplicationContainer serverApps =
        echoServer.Install (csmaNodes.Get (nCsma));
    serverApps.Start (Seconds (1.0));
    serverApps.Stop (Seconds (10.0));

    // ---------------------------------------------------------
    // Step 7: UDP Echo Client on n0 (P2P side)
    //         Target: last CSMA node's IP, port 9
    //         Sends 10 packets of 1024 bytes, 1 pkt/second
    // ---------------------------------------------------------
    UdpEchoClientHelper echoClient (csmaInterfaces.GetAddress (nCsma), 9);
    echoClient.SetAttribute ("MaxPackets", UintegerValue (10));
    echoClient.SetAttribute ("Interval",   TimeValue (Seconds (1.0)));
    echoClient.SetAttribute ("PacketSize", UintegerValue (1024));

    ApplicationContainer clientApps =
        echoClient.Install (p2pNodes.Get (0));
    clientApps.Start (Seconds (2.0));
    clientApps.Stop (Seconds (10.0));

    // ---------------------------------------------------------
    // Step 8: Enable global routing (needed for multi-hop)
    // ---------------------------------------------------------
    Ipv4GlobalRoutingHelper::PopulateRoutingTables ();

    // ---------------------------------------------------------
    // Step 9: Flow Monitor installation
    // ---------------------------------------------------------
    Ptr<FlowMonitor> flowMonitor;
    FlowMonitorHelper flowHelper;
    flowMonitor = flowHelper.InstallAll ();

    // ---------------------------------------------------------
    // Step 10: Enable PCAP tracing
    //          P2P:  bus_trace-0-0.pcap, bus_trace-1-0.pcap
    //          CSMA: bus_trace-1-0.pcap (promiscuous on node 1)
    // ---------------------------------------------------------
    pointToPoint.EnablePcapAll ("bus_trace");
    csma.EnablePcap ("bus_trace", csmaDevices.Get (1), true);

    // ---------------------------------------------------------
    // Step 11: Set node positions for NetAnim
    //   n0(10,25) --P2P-- n1(20,25) --Bus-- n2(40,25) n3(50,25) n4(60,25)
    // ---------------------------------------------------------
    MobilityHelper mobility;
    mobility.SetMobilityModel ("ns3::ConstantPositionMobilityModel");
    mobility.Install (p2pNodes);
    mobility.Install (csmaNodes);

    AnimationInterface anim ("bus_anim.xml");
    AnimationInterface::SetConstantPosition (p2pNodes.Get  (0), 10, 25);
    AnimationInterface::SetConstantPosition (p2pNodes.Get  (1), 20, 25);
    AnimationInterface::SetConstantPosition (csmaNodes.Get (1), 40, 25);
    AnimationInterface::SetConstantPosition (csmaNodes.Get (2), 50, 25);
    AnimationInterface::SetConstantPosition (csmaNodes.Get (3), 60, 25);
    anim.EnablePacketMetadata (true);

    // ---------------------------------------------------------
    // Step 12: Run simulation
    // ---------------------------------------------------------
    Simulator::Stop (Seconds (10.0));
    Simulator::Run ();

    // Serialize flow monitor output → bus_flow.xml
    flowMonitor->SerializeToXmlFile ("bus_flow.xml", true, true);

    Simulator::Destroy ();
    return 0;
}
