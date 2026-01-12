#include "ns3/core-module.h"
#include "ns3/network-module.h"
#include "ns3/internet-module.h"
#include "ns3/point-to-point-module.h"
#include "ns3/applications-module.h"
#include "ns3/ipv4-global-routing-helper.h"
#include "ns3/traffic-control-module.h"

using namespace ns3;

NS_LOG_COMPONENT_DEFINE("05SimpleSendReceiveBdpQueue");

static uint64_t ComputeBdp(const DataRate& bottleneckRate, const Time& rtt) {
    long double bits = (long double)bottleneckRate.GetBitRate() * (long double)rtt.GetSeconds();
    long double bytes = bits / 8.0L;
    if (bytes < 1.0L) {
        return 1;
    }
    return (uint64_t)(bytes + 0.5L);
}

int main(int argc, char* argv[]) {
    std::string accessRateStr = "100Mbps";
    std::string accessDelayStr = "1ms";
    std::string coreRateStr = "10Mbps";
    std::string coreDelayStr = "10ms";
    uint32_t mtu = 1500;

    double simTime = 10.0;
    uint16_t port = 50000;

    CommandLine cmd;
    cmd.AddValue("simTime", "Simulation time (s)", simTime);
    cmd.AddValue("coreRateStr", "Router-to-router link data rate", coreRateStr);
    cmd.AddValue("coreDelayStr", "Router-to-router link delay", coreDelayStr);
    cmd.Parse(argc, argv);

    NodeContainer nodes;
    nodes.Create(4);

    Ptr<Node> sender = nodes.Get(0);
    Ptr<Node> r1 = nodes.Get(1);
    Ptr<Node> r2 = nodes.Get(2);
    Ptr<Node> receiver = nodes.Get(3);

    PointToPointHelper access;
    access.SetDeviceAttribute("DataRate", StringValue(accessRateStr));
    access.SetChannelAttribute("Delay", StringValue(accessDelayStr));
    access.SetDeviceAttribute("Mtu", UintegerValue(mtu));

    PointToPointHelper core;
    core.SetDeviceAttribute("DataRate", StringValue(coreRateStr));
    core.SetChannelAttribute("Delay", StringValue(coreDelayStr));
    core.SetDeviceAttribute("Mtu", UintegerValue(mtu));

    NetDeviceContainer dev_sender_r1 = access.Install(sender, r1);
    NetDeviceContainer dev_r1_r2 = core.Install(r1, r2);
    NetDeviceContainer dev_r2_receiver = access.Install(r2, receiver);

    InternetStackHelper internet;
    internet.Install(nodes);

    DataRate coreRate(coreRateStr);
    Time accessDelay(accessDelayStr);
    Time coreDelay(coreDelayStr);
    Time rtt = 2 * (2 * accessDelay + coreDelay);

    uint64_t bdpBytes = ComputeBdp(coreRate, rtt);

    TrafficControlHelper tch;
    tch.SetRootQueueDisc("ns3::PieQueueDisc", "MaxSize", QueueSizeValue(QueueSize(QueueSizeUnit::BYTES, bdpBytes)));

    Ipv4AddressHelper ipv4;
    ipv4.SetBase("10.0.1.0", "255.255.255.0");
    Ipv4InterfaceContainer if_sender_r1 = ipv4.Assign(dev_sender_r1);
    ipv4.SetBase("10.0.2.0", "255.255.255.0");
    Ipv4InterfaceContainer if_r1_r2 = ipv4.Assign(dev_r1_r2);
    ipv4.SetBase("10.0.3.0", "255.255.255.0");
    Ipv4InterfaceContainer if_r2_receiver = ipv4.Assign(dev_r2_receiver);

    Ipv4GlobalRoutingHelper::PopulateRoutingTables();

    // Application
    // Sink
    Address sinkAddr(InetSocketAddress(if_r2_receiver.GetAddress(1), port));
    PacketSinkHelper sinkHelper("ns3::TcpSocketFactory", sinkAddr);
    ApplicationContainer sinkApps = sinkHelper.Install(receiver);
    sinkApps.Start(Seconds(0.0));
    sinkApps.Stop(Seconds(simTime));

    // Bulk
    BulkSendHelper senderBulk("ns3::TcpSocketFactory", sinkAddr);
    senderBulk.SetAttribute("MaxBytes", UintegerValue(0));
    ApplicationContainer senderApps = senderBulk.Install(sender);
    senderApps.Start(Seconds(1.0));
    senderApps.Stop(Seconds(simTime));

    Ipv4GlobalRoutingHelper g;
    Ptr<OutputStreamWrapper> routingStream = Create<OutputStreamWrapper>(&std::cout);
    g.PrintRoutingTableAllAt(Seconds(0.5), routingStream);

    Simulator::Stop(Seconds(simTime));
    Simulator::Run();

    Ptr<PacketSink> sink = DynamicCast<PacketSink>(sinkApps.Get(0));
    std::cout << "Total bytes received by sink: " << sink->GetTotalRx() << std::endl;

    Simulator::Destroy();
    return 0;
}