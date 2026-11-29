#ifndef TIMERSUBSCRIBER_H
#define TIMERSUBSCRIBER_H

#include <fastdds/dds/domain/DomainParticipant.hpp>
#include <fastdds/dds/subscriber/DataReader.hpp>
#include <fastdds/dds/subscriber/DataReaderListener.hpp>
#include <fastdds/dds/subscriber/Subscriber.hpp>
#include <QObject>

class SubListener : public QObject, public eprosima::fastdds::dds::DataReaderListener
{
    Q_OBJECT
public:

    SubListener() = default;

    ~SubListener() override = default;

    void on_data_available(
            eprosima::fastdds::dds::DataReader* reader) override;

    void on_subscription_matched(
            eprosima::fastdds::dds::DataReader* reader,
            const eprosima::fastdds::dds::SubscriptionMatchedStatus& info) override;

    int matched = 0;

signals:
    void timerMsg(const QString& msg);
};

class TimerSubscriber : public QObject
{
    Q_OBJECT
public:
    explicit TimerSubscriber(QObject *parent = nullptr);
    virtual ~TimerSubscriber();
    bool init();
    void run();

private:
    eprosima::fastdds::dds::DomainParticipant* participant_;
    eprosima::fastdds::dds::Subscriber* subscriber_;
    eprosima::fastdds::dds::Topic* topic_;
    eprosima::fastdds::dds::DataReader* reader_;
    eprosima::fastdds::dds::TypeSupport type_;

    SubListener listener_;

signals:
    void timerMsg(const QString& msg);
};

#endif // TIMERSUBSCRIBER_H
