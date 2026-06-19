/*
 * ============================================================
 *  HOW TO RUN:
 *    ./ns3 run scratch/Q8_UDP-clientAndServer
 *
 *  GENERATED PCAP FILES:
 *    udp_cli_ser-0-0.pcap   (Node 0 - Client side)
 *    udp_cli_ser-1-0.pcap   (Node 1 - Server side)
 *
 *  WIRESHARK ANALYSIS:
 *    1. Open Wireshark
 *    2. File → Open → select udp_cli_ser-*.pcap
 *    3. Analyse UDP packets, Source/Dest IP, Packet Length,
 *       Time Intervals, Protocol Info, Transmission Details
 * ============================================================
 */

#include "ns3/core-module.h"
#include "ns3/network-module.h"
#include "ns3/internet-module.h"
#include "ns3/csma-module.h"
#include "ns3/applications-module.h"

using namespace ns3;

NS_LOG_COMPONENT_DEFINE ("UdpClientServerExample");

int main (int argc, char *argv[])
{
    // ---------------------------------------------------------
    // Step 1: Create 2 nodes (Node 0 = Client, Node 1 = Server)
    // ---------------------------------------------------------
    NodeContainer nodes;
    nodes.Create (2);

    // ---------------------------------------------------------
    // Step 2: Create CSMA (Bus/Ethernet-like) channel
    // ---------------------------------------------------------
    CsmaHelper csma;
    csma.SetChannelAttribute ("DataRate", StringValue ("100Mbps"));
    csma.SetChannelAttribute ("Delay", TimeValue (NanoSeconds (6560)));

    // ---------------------------------------------------------
    // Step 3: Install network devices on both nodes
    // ---------------------------------------------------------
    NetDeviceContainer devices;
    devices = csma.Install (nodes);

    // ---------------------------------------------------------
    // Step 4: Install Internet (TCP/IP) stack on both nodes
    // ---------------------------------------------------------
    InternetStackHelper stack;
    stack.Install (nodes);

    // ---------------------------------------------------------
    // Step 5: Assign IP addresses (subnet 10.1.1.0/24)
    // ---------------------------------------------------------
    Ipv4AddressHelper address;
    address.SetBase ("10.1.1.0", "255.255.255.0");
    Ipv4InterfaceContainer interfaces;
    interfaces = address.Assign (devices);

    // ---------------------------------------------------------
    // Step 6: Create UDP Server on Node 1 (port 4000)
    //         Starts at t=1s, Stops at t=10s
    // ---------------------------------------------------------
    UdpServerHelper server (4000);
    ApplicationContainer serverApps;
    serverApps = server.Install (nodes.Get (1));
    serverApps.Start (Seconds (1.0));
    serverApps.Stop (Seconds (10.0));

    // ---------------------------------------------------------
    // Step 7: Create UDP Client on Node 0
    //         Sends 10 packets of 1024 bytes, 1 packet/second
    //         Starts at t=2s (server must be ready first)
    // ---------------------------------------------------------
    UdpClientHelper client (interfaces.GetAddress (1), 4000);
    client.SetAttribute ("MaxPackets", UintegerValue (10));
    client.SetAttribute ("Interval",   TimeValue (Seconds (1.0)));
    client.SetAttribute ("PacketSize", UintegerValue (1024));

    ApplicationContainer clientApps;
    clientApps = client.Install (nodes.Get (0));
    clientApps.Start (Seconds (2.0));
    clientApps.Stop (Seconds (10.0));

    // ---------------------------------------------------------
    // Step 8: Enable PCAP tracing on all CSMA devices
    //         Output files: udp_cli_ser-0-0.pcap
    //                       udp_cli_ser-1-0.pcap
    // ---------------------------------------------------------
    csma.EnablePcapAll ("udp_cli_ser", true);

    // ---------------------------------------------------------
    // Step 9: Run and clean up simulation
    // ---------------------------------------------------------
    Simulator::Run ();
    Simulator::Destroy ();

    return 0;
}
