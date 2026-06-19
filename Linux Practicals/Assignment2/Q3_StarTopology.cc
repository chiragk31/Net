/*
 * ============================================================
 *  Topology (default 8 spokes):
 *
 *      n2  n3  n4
 *       \  |  /
 *    n1--[HUB]--n5
 *       /  |  \
 *      n8  n7  n6
 *
 *  Hub (n0): TCP Packet Sink (port 50000)
 *  Spokes  : OnOff TCP senders → all send to Hub
 *
 *  HOW TO RUN:
 *    ./ns3 run scratch/Q3_StarTopology
 *    ./ns3 run "scratch/Q3_StarTopology --nSpokes=6"
 *
 *  GENERATED FILES:
 *    star_anim.xml             → Open in NetAnim
 *    star_flow.xml             → Flow Monitor stats
 *    star_trace-X-0.pcap       → PCAP per spoke link (X = 0..nSpokes)
 *
 *  NETANIM STEPS:
 *    1. cd ~/netanim  &&  ./NetAnim
 *    2. File → Open → star_anim.xml
 *    3. Press Play
 *
 *  WIRESHARK STEPS:
 *    wireshark star_trace-0-0.pcap
 * ============================================================
 */

#include "ns3/core-module.h"
#include "ns3/network-module.h"
#include "ns3/netanim-module.h"
#include "ns3/internet-module.h"
#include "ns3/point-to-point-module.h"
#include "ns3/applications-module.h"
#include "ns3/point-to-point-layout-module.h"
#include "ns3/flow-monitor-module.h"
#include "ns3/mobility-module.h"
#include <cmath>

using namespace ns3;

NS_LOG_COMPONENT_DEFINE ("Q3_StarTopology");

int main (int argc, char *argv[])
{
    // Default packet size and data rate for OnOff spoke apps
    Config::SetDefault ("ns3::OnOffApplication::PacketSize",
                        UintegerValue (137));
    Config::SetDefault ("ns3::OnOffApplication::DataRate",
                        StringValue ("14kb/s"));

    // Default: 8 spoke nodes around the hub
    uint32_t nSpokes = 8;

    CommandLine cmd (__FILE__);
    cmd.AddValue ("nSpokes", "Number of spoke nodes in the star", nSpokes);
    cmd.Parse (argc, argv);

    // ---------------------------------------------------------
    // Step 1: Build Star topology using PointToPointStarHelper
    //         Hub = Node 0, Spokes = Nodes 1..nSpokes
    //         Each spoke-hub link: 5 Mbps, 2 ms delay
    // ---------------------------------------------------------
    NS_LOG_INFO ("Building Star topology...");
    PointToPointHelper pointToPoint;
    pointToPoint.SetDeviceAttribute  ("DataRate", StringValue ("5Mbps"));
    pointToPoint.SetChannelAttribute ("Delay",    StringValue ("2ms"));

    PointToPointStarHelper star (nSpokes, pointToPoint);

    // ---------------------------------------------------------
    // Step 2: Install Internet stack on all nodes
    // ---------------------------------------------------------
    NS_LOG_INFO ("Installing Internet stack...");
    InternetStackHelper internet;
    star.InstallStack (internet);

    // ---------------------------------------------------------
    // Step 3: Assign IP addresses
    //         Each spoke-hub link gets its own /24 subnet
    //         starting at 10.1.1.0
    // ---------------------------------------------------------
    NS_LOG_INFO ("Assigning IP addresses...");
    star.AssignIpv4Addresses (
        Ipv4AddressHelper ("10.1.1.0", "255.255.255.0"));

    // ---------------------------------------------------------
    // Step 4: TCP Packet Sink on the Hub (Node 0), port 50000
    //         Accepts connections from all spokes
    // ---------------------------------------------------------
    NS_LOG_INFO ("Installing Hub (Sink) application...");
    uint16_t port = 50000;
    Address hubLocalAddress (
        InetSocketAddress (Ipv4Address::GetAny (), port));

    PacketSinkHelper packetSinkHelper (
        "ns3::TcpSocketFactory", hubLocalAddress);

    ApplicationContainer hubApp =
        packetSinkHelper.Install (star.GetHub ());
    hubApp.Start (Seconds (1.0));
    hubApp.Stop (Seconds (10.0));

    // ---------------------------------------------------------
    // Step 5: OnOff TCP clients on every spoke node
    //         All send to hub, continuously (OnTime=1, OffTime=0)
    // ---------------------------------------------------------
    NS_LOG_INFO ("Installing Spoke (Client) applications...");
    OnOffHelper onOffHelper ("ns3::TcpSocketFactory", Address ());
    onOffHelper.SetAttribute ("OnTime",
        StringValue ("ns3::ConstantRandomVariable[Constant=1]"));
    onOffHelper.SetAttribute ("OffTime",
        StringValue ("ns3::ConstantRandomVariable[Constant=0]"));

    ApplicationContainer spokeApps;
    for (uint32_t i = 0; i < star.SpokeCount (); ++i)
    {
        AddressValue remoteAddress (
            InetSocketAddress (star.GetHubIpv4Address (i), port));
        onOffHelper.SetAttribute ("Remote", remoteAddress);
        spokeApps.Add (onOffHelper.Install (star.GetSpokeNode (i)));
    }
    spokeApps.Start (Seconds (1.0));
    spokeApps.Stop (Seconds (10.0));

    // ---------------------------------------------------------
    // Step 6: Enable global static routing
    // ---------------------------------------------------------
    NS_LOG_INFO ("Enabling global routing...");
    Ipv4GlobalRoutingHelper::PopulateRoutingTables ();

    // ---------------------------------------------------------
    // Step 7: PCAP tracing on all P2P devices
    //         Output: star_trace-0-0.pcap, star_trace-1-0.pcap ...
    // ---------------------------------------------------------
    NS_LOG_INFO ("Enabling PCAP tracing...");
    pointToPoint.EnablePcapAll ("star_trace");

    // ---------------------------------------------------------
    // Step 8: Flow Monitor installation
    // ---------------------------------------------------------
    Ptr<FlowMonitor> flowMonitor;
    FlowMonitorHelper flowHelper;
    flowMonitor = flowHelper.InstallAll ();

    // ---------------------------------------------------------
    // Step 9: NetAnim — place hub at center, spokes in a circle
    // ---------------------------------------------------------
    MobilityHelper mobility;
    mobility.SetMobilityModel ("ns3::ConstantPositionMobilityModel");
    mobility.Install (star.GetHub ());
    for (uint32_t i = 0; i < star.SpokeCount (); ++i)
        mobility.Install (star.GetSpokeNode (i));

    AnimationInterface anim ("star_anim.xml");
    anim.EnablePacketMetadata (true);

    // Hub at center (50, 50)
    anim.SetConstantPosition (star.GetHub (), 50.0, 50.0);

    // Spokes arranged in a circle of radius 30 around the hub
    double radius  = 30.0;
    double centerX = 50.0;
    double centerY = 50.0;
    for (uint32_t i = 0; i < star.SpokeCount (); ++i)
    {
        double theta = 2.0 * M_PI * i / star.SpokeCount ();
        double x     = centerX + radius * std::cos (theta);
        double y     = centerY + radius * std::sin (theta);
        anim.SetConstantPosition (star.GetSpokeNode (i), x, y);
    }

    // ---------------------------------------------------------
    // Step 10: Run simulation
    // ---------------------------------------------------------
    NS_LOG_INFO ("Running simulation...");
    Simulator::Stop (Seconds (10.0));
    Simulator::Run ();

    // Serialize flow monitor output → star_flow.xml
    flowMonitor->SerializeToXmlFile ("star_flow.xml", true, true);

    Simulator::Destroy ();
    NS_LOG_INFO ("Done. Check star_anim.xml, star_flow.xml, star_trace-*.pcap");
    return 0;
}
