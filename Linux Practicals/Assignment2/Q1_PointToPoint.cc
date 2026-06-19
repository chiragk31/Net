/*
 * ============================================================
 *  Topology:
 *
 *   Node0 ----[P2P 5Mbps/2ms]---- Node1
 *  (Client)                      (Server)
 *   10.1.1.1                     10.1.1.2
 *
 *  HOW TO RUN:
 *    ./ns3 run scratch/Q1_PointToPoint
 *
 *  GENERATED FILES:
 *    p2p_anim.xml          → Open in NetAnim for visualization
 *    p2p_flow.xml          → Flow Monitor performance stats
 *    p2p_trace-0-0.pcap    → Node 0 (Client) traffic
 *    p2p_trace-1-0.pcap    → Node 1 (Server) traffic
 *
 *  NETANIM STEPS:
 *    1. cd ~/netanim  &&  ./NetAnim
 *    2. File → Open → select p2p_anim.xml
 *    3. Press Play to animate packet flow
 *
 *  WIRESHARK STEPS:
 *    wireshark p2p_trace-0-0.pcap
 * ============================================================
 */

#include "ns3/core-module.h"
#include "ns3/network-module.h"
#include "ns3/internet-module.h"
#include "ns3/point-to-point-module.h"
#include "ns3/applications-module.h"
#include "ns3/netanim-module.h"
#include "ns3/mobility-module.h"
#include "ns3/flow-monitor-module.h"

using namespace ns3;

NS_LOG_COMPONENT_DEFINE ("Q1_PointToPoint");

int main (int argc, char *argv[])
{
    CommandLine cmd (__FILE__);
    cmd.Parse (argc, argv);

    // Enable logging for UDP Echo applications
    LogComponentEnable ("UdpEchoClientApplication", LOG_LEVEL_INFO);
    LogComponentEnable ("UdpEchoServerApplication", LOG_LEVEL_INFO);

    // ---------------------------------------------------------
    // Step 1: Create 2 nodes
    //         Node 0 = UDP Echo Client
    //         Node 1 = UDP Echo Server
    // ---------------------------------------------------------
    NodeContainer nodes;
    nodes.Create (2);

    // ---------------------------------------------------------
    // Step 2: Create Point-to-Point link
    //         DataRate: 5 Mbps, Delay: 2 ms
    // ---------------------------------------------------------
    PointToPointHelper pointToPoint;
    pointToPoint.SetDeviceAttribute ("DataRate", StringValue ("5Mbps"));
    pointToPoint.SetChannelAttribute ("Delay", StringValue ("2ms"));

    // Install P2P devices on both nodes
    NetDeviceContainer devices;
    devices = pointToPoint.Install (nodes);

    // ---------------------------------------------------------
    // Step 3: Install Internet (TCP/IP) stack
    // ---------------------------------------------------------
    InternetStackHelper stack;
    stack.Install (nodes);

    // ---------------------------------------------------------
    // Step 4: Assign IP addresses (subnet 10.1.1.0/24)
    //         Node 0 → 10.1.1.1
    //         Node 1 → 10.1.1.2
    // ---------------------------------------------------------
    Ipv4AddressHelper address;
    address.SetBase ("10.1.1.0", "255.255.255.0");
    Ipv4InterfaceContainer interfaces = address.Assign (devices);

    // ---------------------------------------------------------
    // Step 5: Create UDP Echo Server on Node 1 (port 9)
    //         Starts at t=1s, Stops at t=10s
    // ---------------------------------------------------------
    UdpEchoServerHelper echoServer (9);
    ApplicationContainer serverApps = echoServer.Install (nodes.Get (1));
    serverApps.Start (Seconds (1.0));
    serverApps.Stop (Seconds (10.0));

    // ---------------------------------------------------------
    // Step 6: Create UDP Echo Client on Node 0
    //         Sends 1 packet of 1024 bytes every second
    //         Starts at t=2s (server must be ready first)
    // ---------------------------------------------------------
    UdpEchoClientHelper echoClient (interfaces.GetAddress (1), 9);
    echoClient.SetAttribute ("MaxPackets", UintegerValue (1));
    echoClient.SetAttribute ("Interval",   TimeValue (Seconds (1.0)));
    echoClient.SetAttribute ("PacketSize", UintegerValue (1024));

    ApplicationContainer clientApps = echoClient.Install (nodes.Get (0));
    clientApps.Start (Seconds (2.0));
    clientApps.Stop (Seconds (10.0));

    // ---------------------------------------------------------
    // Step 7: Set fixed positions for NetAnim visualization
    //         Node 0 at (10, 25), Node 1 at (40, 25)
    // ---------------------------------------------------------
    MobilityHelper mobility;
    mobility.SetMobilityModel ("ns3::ConstantPositionMobilityModel");
    mobility.Install (nodes);

    AnimationInterface anim ("p2p_anim.xml");
    AnimationInterface::SetConstantPosition (nodes.Get (0), 10, 25);
    AnimationInterface::SetConstantPosition (nodes.Get (1), 40, 25);
    anim.EnablePacketMetadata (true);

    // ---------------------------------------------------------
    // Step 8: Enable PCAP tracing on all P2P devices
    //         Output: p2p_trace-0-0.pcap, p2p_trace-1-0.pcap
    // ---------------------------------------------------------
    pointToPoint.EnablePcapAll ("p2p_trace");

    // ---------------------------------------------------------
    // Step 9: Install Flow Monitor on all nodes
    //         Measures: Throughput, Delay, Packet Loss
    // ---------------------------------------------------------
    Ptr<FlowMonitor> flowMonitor;
    FlowMonitorHelper flowHelper;
    flowMonitor = flowHelper.InstallAll ();

    // ---------------------------------------------------------
    // Step 10: Run simulation until t=10s
    // ---------------------------------------------------------
    Simulator::Stop (Seconds (10.0));
    Simulator::Run ();

    // Serialize flow monitor stats to XML
    // Output: p2p_flow.xml
    flowMonitor->SerializeToXmlFile ("p2p_flow.xml", true, true);

    Simulator::Destroy ();
    return 0;
}
