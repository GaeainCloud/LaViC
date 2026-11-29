
#include "WSListener.hpp"

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// WSListener

void WSListener::sendMessage(const oatpp::String &message,bool bBinary)
{
    class SendMessageCoroutine : public oatpp::async::Coroutine<SendMessageCoroutine> {
    private:
        oatpp::async::Lock* m_lock;
        std::shared_ptr<AsyncWebSocket> m_websocket;
        oatpp::String m_message;
        bool m_bBinary;
    public:

        SendMessageCoroutine(oatpp::async::Lock* lock,
                             const std::shared_ptr<AsyncWebSocket>& websocket,
                             const oatpp::String& message,
                             bool bBinary = false)
            : m_lock(lock)
            , m_websocket(websocket)
            , m_message(message)
            , m_bBinary(bBinary)
        {}

        Action act() override {
            if(m_bBinary)
            {
                return oatpp::async::synchronize(m_lock, m_websocket->sendOneFrameBinaryAsync(m_message)).next(finish());
            }
            else
            {
                return oatpp::async::synchronize(m_lock, m_websocket->sendOneFrameTextAsync(m_message)).next(finish());
            }
        }

    };

    executor->execute<SendMessageCoroutine>(&m_writeLock, m_socket, message, bBinary);
}

oatpp::async::CoroutineStarter WSListener::onPing(const std::shared_ptr<AsyncWebSocket>& socket, const oatpp::String& message) {
  OATPP_LOGD(TAG, "onPing");
  return socket->sendPongAsync(message);
}

oatpp::async::CoroutineStarter WSListener::onPong(const std::shared_ptr<AsyncWebSocket>& socket, const oatpp::String& message) {
  OATPP_LOGD(TAG, "onPong");
  return nullptr; // do nothing
}

oatpp::async::CoroutineStarter WSListener::onClose(const std::shared_ptr<AsyncWebSocket>& socket, v_uint16 code, const oatpp::String& message) {
  OATPP_LOGD(TAG, "onClose code=%d", code);
  return nullptr; // do nothing
}

oatpp::async::CoroutineStarter WSListener::readMessage(const std::shared_ptr<AsyncWebSocket>& socket, v_uint8 opcode, p_char8 data, oatpp::v_io_size size) {

  if(size == 0) { // message transfer finished

    auto wholeMessage = m_messageBuffer.toString();
    m_messageBuffer.setCurrentPosition(0);

    OATPP_LOGD(TAG, "onMessage message='%s'", wholeMessage->c_str());

    /* Send message in reply */
    return socket->sendOneFrameTextAsync( "Hello from oatpp!: " + wholeMessage);

  } else if(size > 0) { // message frame received
    m_messageBuffer.writeSimple(data, size);
  }

  return nullptr; // do nothing

}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// WSInstanceListener

std::atomic<v_int32> WSInstanceListener::SOCKETS(0);

void WSInstanceListener::onAfterCreate_NonBlocking(const std::shared_ptr<WSListener::AsyncWebSocket>& socket, const std::shared_ptr<const ParameterMap>& params) {

  if(!m_connectSockets.contains(socket))
  {
    SOCKETS ++;
    OATPP_LOGD(TAG, "New Incoming Connection. Connection count=%d", SOCKETS.load());
    /* In this particular case we create one WSListener per each connection */
    /* Which may be redundant in many cases */
    std::shared_ptr<WSListener> listener = std::make_shared<WSListener>(socket);
    m_connectSockets.push_back(socket);
    socket->setListener(listener);
  }
}

void WSInstanceListener::onBeforeDestroy_NonBlocking(const std::shared_ptr<WSListener::AsyncWebSocket>& socket) {

  if(m_connectSockets.contains(socket))
  {
    SOCKETS --;
    OATPP_LOGD(TAG, "Connection closed. Connection count=%d", SOCKETS.load());
    m_connectSockets.removeAll(socket);
    socket->setListener(nullptr);
  }
}

void WSInstanceListener::transmitData(const unsigned char *pData, uint32_t iLen, bool bBinary)
{
  auto itor = m_connectSockets.begin();
  while(itor != m_connectSockets.end())
  {
    std::shared_ptr<WSListener::AsyncWebSocket> & socket = *itor;
    if(socket)
    {
        auto wsListener = std::static_pointer_cast<WSListener>(socket->getListener());
        std::string binary((char *)pData, iLen);
        wsListener->sendMessage(binary,bBinary);
    }
    itor++;
  }
}
