/*
 * ============================================================
 *  HOW TO RUN:
 *    ./ns3 run scratch/Q10_FTP
 *
 *  GENERATED PCAP FILES:
 *    ftp-0-0.pcap   (Node 0 - FTP Client side)
 *    ftp-1-0.pcap   (Node 1 - FTP Server/Sink side)
 *
 *  WIRESHARK ANALYSIS:
 *    1. Open Wireshark
 *    2. File → Open → select ftp-*.pcap
 *    3. Observe:
 *       - TCP protocol usage
 *       - File transfer through Port 21
 *       - Reliable communication (ACKs, retransmissions)
 *       - Upload/Download packet flow
 *       - Used in servers and website hosting scenarios
 * ============================================================
 */

#include "ns3/core-module.h"
#include "ns3/network-module.h"
#include "ns3/internet-module.h"
#include "ns3/point-to-point-module.h"
#include "ns3/applications-module.h"

using namespace ns3;

NS_LOG_COMPONENT_DEFINE ("FTPExample");

int main (int argc, char *argv[])
{
    // ---------------------------------------------------------
    // Step 1: Create 2 nodes (Node 0 = FTP Client,
    //                         Node 1 = FTP Server/Sink)
    // ---------------------------------------------------------
    NodeContainer nodes;
    nodes.Create (2);

    // ---------------------------------------------------------
    // Step 2: Configure Point-to-Point channel
    //         DataRate: 5 Mbps, Propagation delay: 2 ms
    // ---------------------------------------------------------
    PointToPointHelper pointToPoint;
    pointToPoint.SetDeviceAttribute ("DataRate",
                                     StringValue ("5Mbps"));
    pointToPoint.SetChannelAttribute ("Delay",
                                      StringValue ("2ms"));

    // ---------------------------------------------------------
    // Step 3: Install devices on both nodes
    // ---------------------------------------------------------
    NetDeviceContainer devices;
    devices = pointToPoint.Install (nodes);

    // ---------------------------------------------------------
    // Step 4: Install Internet (TCP/IP) stack on both nodes
    // ---------------------------------------------------------
    InternetStackHelper stack;
    stack.Install (nodes);

    // ---------------------------------------------------------
    // Step 5: Assign IP addresses (subnet 10.1.1.0/24)
    //         Node 0 → 10.1.1.1  (FTP Client)
    //         Node 1 → 10.1.1.2  (FTP Server)
    // ---------------------------------------------------------
    Ipv4AddressHelper address;
    address.SetBase ("10.1.1.0",
                     "255.255.255.0");
    Ipv4InterfaceContainer interfaces;
    interfaces = address.Assign (devices);

    // ---------------------------------------------------------
    // Step 6: FTP uses port 21
    // ---------------------------------------------------------
    uint16_t port = 21;

    // ---------------------------------------------------------
    // Step 7: Create TCP Server (Packet Sink) on Node 1
    //         Listens on any IP, port 21
    //         Starts at t=1s, Stops at t=10s
    // ---------------------------------------------------------
    PacketSinkHelper sink (
        "ns3::TcpSocketFactory",
        InetSocketAddress (Ipv4Address::GetAny (), port)
    );

    ApplicationContainer sinkApps;
    sinkApps = sink.Install (nodes.Get (1));

    sinkApps.Start (Seconds (1.0));
    sinkApps.Stop (Seconds (10.0));

    // ---------------------------------------------------------
    // Step 8: Create FTP Client (OnOff) on Node 0
    //         Sends continuously at 1 Mbps (OnTime=1, OffTime=0)
    //         Packet size: 1024 bytes
    //         Starts at t=2s (server must be ready first)
    // ---------------------------------------------------------
    OnOffHelper client (
        "ns3::TcpSocketFactory",
        InetSocketAddress (interfaces.GetAddress (1), port)
    );

    client.SetAttribute ("DataRate",
                         StringValue ("1Mbps"));

    client.SetAttribute ("PacketSize",
                         UintegerValue (1024));

    client.SetAttribute ("OnTime",
                         StringValue ("ns3::ConstantRandomVariable[Constant=1]"));

    client.SetAttribute ("OffTime",
                         StringValue ("ns3::ConstantRandomVariable[Constant=0]"));

    // ---------------------------------------------------------
    // Step 9: Install client application on Node 0
    // ---------------------------------------------------------
    ApplicationContainer clientApps;
    clientApps = client.Install (nodes.Get (0));

    clientApps.Start (Seconds (2.0));
    clientApps.Stop (Seconds (10.0));

    // ---------------------------------------------------------
    // Step 10: Enable PCAP tracing on all Point-to-Point devices
    //          Output files: ftp-0-0.pcap
    //                        ftp-1-0.pcap
    // ---------------------------------------------------------
    pointToPoint.EnablePcapAll ("ftp", true);

    // ---------------------------------------------------------
    // Step 11: Run and clean up simulation
    // ---------------------------------------------------------
    Simulator::Run ();
    Simulator::Destroy ();

    return 0;
}
