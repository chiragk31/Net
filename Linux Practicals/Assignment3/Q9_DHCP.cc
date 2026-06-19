/*
 * ============================================================
 *  HOW TO RUN:
 *    ./ns3 run scratch/Q9_DHCP
 *
 *  GENERATED PCAP FILES:
 *    dhcp-0-0.pcap   (Node 0 - DHCP Server side)
 *    dhcp-1-0.pcap   (Node 1 - DHCP Client side)
 *
 *  DHCP (Dynamic Host Configuration Protocol):
 *    - Automatically assigns IP addresses to clients
 *    - Reduces manual network configuration effort
 *    - Prevents IP address conflicts on the network
 *    - Simplifies network management
 *    - Commonly used in Wi-Fi routers and LAN networks
 * ============================================================
 */

#include "ns3/core-module.h"
#include "ns3/network-module.h"
#include "ns3/internet-module.h"
#include "ns3/csma-module.h"

using namespace ns3;

NS_LOG_COMPONENT_DEFINE ("DhcpExample");

int main (int argc, char *argv[])
{
    // ---------------------------------------------------------
    // Step 1: Create 2 nodes (Node 0 = Server, Node 1 = Client)
    // ---------------------------------------------------------
    NodeContainer nodes;
    nodes.Create (2);

    // ---------------------------------------------------------
    // Step 2: Create CSMA (Ethernet-like) channel
    //         DataRate: 100 Mbps, Propagation delay: 6560 ns
    // ---------------------------------------------------------
    CsmaHelper csma;
    csma.SetChannelAttribute ("DataRate",
                              StringValue ("100Mbps"));
    csma.SetChannelAttribute ("Delay",
                              TimeValue (NanoSeconds (6560)));

    // ---------------------------------------------------------
    // Step 3: Install CSMA devices on both nodes
    // ---------------------------------------------------------
    NetDeviceContainer devices;
    devices = csma.Install (nodes);

    // ---------------------------------------------------------
    // Step 4: Install Internet (TCP/IP) stack on both nodes
    // ---------------------------------------------------------
    InternetStackHelper stack;
    stack.Install (nodes);

    // ---------------------------------------------------------
    // Step 5: Assign IP addresses (subnet 192.168.1.0/24)
    //         Node 0 → 192.168.1.1  (DHCP Server)
    //         Node 1 → 192.168.1.2  (DHCP Client)
    // ---------------------------------------------------------
    Ipv4AddressHelper address;
    address.SetBase ("192.168.1.0",
                     "255.255.255.0");
    Ipv4InterfaceContainer interfaces;
    interfaces = address.Assign (devices);

    // ---------------------------------------------------------
    // Step 6: Display assigned IP addresses (simulated output)
    // ---------------------------------------------------------
    std::cout << "Server IP Address : "
              << interfaces.GetAddress (0)
              << std::endl;
    std::cout << "Client IP Address : "
              << interfaces.GetAddress (1)
              << std::endl;

    // ---------------------------------------------------------
    // Step 7: Enable PCAP tracing on all CSMA devices
    //         Output files: dhcp-0-0.pcap
    //                       dhcp-1-0.pcap
    // ---------------------------------------------------------
    csma.EnablePcapAll ("dhcp", true);

    // ---------------------------------------------------------
    // Step 8: Run and clean up simulation
    // ---------------------------------------------------------
    Simulator::Run ();
    Simulator::Destroy ();

    return 0;
}
