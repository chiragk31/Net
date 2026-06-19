/*
 * ============================================================
 *  Metrics Evaluated:
 *    - Throughput
 *    - Delay
 *    - Response Time
 *    - Packet Loss
 *    - Dropped Packets
 *
 *  HOW TO RUN:
 *    ./ns3 run scratch/Q12_performance
 *
 *  GENERATED PCAP FILES:
 *    performance-0-0.pcap   (Node 0 - Client side)
 *    performance-1-0.pcap   (Node 1 - Server/Sink side)
 *
 *  WIRESHARK ANALYSIS STEPS:
 *
 *  1. Throughput:
 *     Go to: Statistics → Summary
 *     Observe: Total packets, Avg bytes/sec, Avg packets/sec
 *
 *  2. Delay:
 *     Click any packet → observe:
 *       Time, Time Delta, Arrival Time
 *
 *  3. Response Time:
 *     Observe Request packet time and Reply packet time.
 *     Difference = Response Time
 *
 *  4. Packet Loss:
 *     Apply filter: tcp.analysis.retransmission
 *     Retransmission packets indicate packet loss.
 *
 *  5. Dropped Packets:
 *     Observe: Missing sequence numbers, Retransmissions,
 *              Queue overflow behaviour
 * ============================================================
 */

#include "ns3/core-module.h"
#include "ns3/network-module.h"
#include "ns3/internet-module.h"
#include "ns3/point-to-point-module.h"
#include "ns3/applications-module.h"

using namespace ns3;

int main ()
{
    // ---------------------------------------------------------
    // Step 1: Create 2 nodes
    //         Node 0 = TCP Client (OnOff)
    //         Node 1 = TCP Server (PacketSink)
    // ---------------------------------------------------------
    NodeContainer nodes;
    nodes.Create (2);

    // ---------------------------------------------------------
    // Step 2: Configure Point-to-Point link
    //         DataRate: 5 Mbps, Delay: 2 ms
    // ---------------------------------------------------------
    PointToPointHelper pointToPoint;
    pointToPoint.SetDeviceAttribute ("DataRate",
                                     StringValue ("5Mbps"));
    pointToPoint.SetChannelAttribute ("Delay",
                                      StringValue ("2ms"));

    // ---------------------------------------------------------
    // Step 3: Install P2P devices on both nodes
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
    //         Node 0 → 10.1.1.1
    //         Node 1 → 10.1.1.2
    // ---------------------------------------------------------
    Ipv4AddressHelper address;
    address.SetBase ("10.1.1.0",
                     "255.255.255.0");
    Ipv4InterfaceContainer interfaces;
    interfaces = address.Assign (devices);

    // ---------------------------------------------------------
    // Step 6: Create TCP Server (Packet Sink) on Node 1
    //         Port 9, accepts any incoming TCP connection
    //         Starts at t=0s, Stops at t=10s
    // ---------------------------------------------------------
    uint16_t port = 9;
    PacketSinkHelper sink (
        "ns3::TcpSocketFactory",
        InetSocketAddress (Ipv4Address::GetAny (), port)
    );
    ApplicationContainer sinkApps =
        sink.Install (nodes.Get (1));
    sinkApps.Start (Seconds (0.0));
    sinkApps.Stop (Seconds (10.0));

    // ---------------------------------------------------------
    // Step 7: Create TCP Client (OnOff) on Node 0
    //         Sends 1 Mbps continuously, 1024-byte packets
    //         Starts at t=1s, Stops at t=10s
    // ---------------------------------------------------------
    OnOffHelper client (
        "ns3::TcpSocketFactory",
        InetSocketAddress (interfaces.GetAddress (1), port)
    );
    client.SetAttribute ("DataRate",
                         StringValue ("1Mbps"));
    client.SetAttribute ("PacketSize",
                         UintegerValue (1024));
    ApplicationContainer clientApps =
        client.Install (nodes.Get (0));
    clientApps.Start (Seconds (1.0));
    clientApps.Stop (Seconds (10.0));

    // ---------------------------------------------------------
    // Step 8: Enable PCAP tracing on all P2P devices
    //         Output files: performance-0-0.pcap
    //                       performance-1-0.pcap
    // ---------------------------------------------------------
    pointToPoint.EnablePcapAll ("performance");

    // ---------------------------------------------------------
    // Step 9: Run and clean up simulation
    // ---------------------------------------------------------
    Simulator::Run ();
    Simulator::Destroy ();

    return 0;
}

/*
 * ============================================================
 *  HOW TO ANALYSE IN WIRESHARK
 * ============================================================
 *
 *  1. RUN SIMULATION:
 *       ./ns3 run scratch/Q12_performance
 *
 *  2. CHECK GENERATED FILES:
 *       ls
 *     You will see:
 *       performance-0-0.pcap
 *       performance-1-0.pcap
 *
 *  3. OPEN WIRESHARK:
 *       wireshark
 *
 *  ──────────────────────────────────────────────
 *  ANALYSE THROUGHPUT:
 *    Statistics → Summary
 *    Observe:
 *      • Total packets captured
 *      • Average bytes per second
 *      • Average packets per second
 *
 *  ──────────────────────────────────────────────
 *  ANALYSE DELAY:
 *    Click any packet in the list.
 *    Observe in packet details:
 *      • Time          → absolute time of packet
 *      • Time Delta    → time from previous packet
 *      • Arrival Time  → when packet arrived
 *    These values indicate end-to-end packet delay.
 *
 *  ──────────────────────────────────────────────
 *  ANALYSE RESPONSE TIME:
 *    Find a TCP Request packet (e.g., SYN).
 *    Find the corresponding Reply (SYN-ACK).
 *    Response Time = Reply Time − Request Time
 *
 *  ──────────────────────────────────────────────
 *  ANALYSE PACKET LOSS:
 *    Apply filter in Wireshark:
 *      tcp.analysis.retransmission
 *    If retransmission packets appear → packet loss occurred.
 *
 *  ──────────────────────────────────────────────
 *  ANALYSE DROPPED PACKETS:
 *    Observe:
 *      • Missing sequence numbers in TCP stream
 *      • Retransmissions (due to timeout)
 *      • Queue overflow behaviour
 *    Use: Statistics → TCP Stream Graphs → Sequence Numbers
 *
 * ============================================================
 */
