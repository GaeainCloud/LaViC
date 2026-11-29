
#ifndef WSListener_hpp
#define WSListener_hpp

#include <QList>
#include "oatpp-websocket/AsyncConnectionHandler.hpp"
#include "oatpp-websocket/AsyncWebSocket.hpp"
#include "oatpp/core/async/Lock.hpp"
#include "oatpp/core/async/Executor.hpp"
#include "oatpp/core/macro/component.hpp"
/**
 * WebSocket listener listens on incoming WebSocket events.
 */
class WSListener : public oatpp::websocket::AsyncWebSocket::Listener {
private:
  static constexpr const char* TAG = "Server_WSListener";
private:
  /**
   * Buffer for messages. Needed for multi-frame messages.
   */
  oatpp::data::stream::BufferOutputStream m_messageBuffer;

    /**
   * Lock for synchronization of writes to the web socket.
   */
    oatpp::async::Lock m_writeLock;

private:
    std::shared_ptr<AsyncWebSocket> m_socket;

    /**
   * Inject async executor object.
   */
    OATPP_COMPONENT(std::shared_ptr<oatpp::async::Executor>, executor);

public:

    WSListener(const std::shared_ptr<AsyncWebSocket>& socket)
        : m_socket(socket)
    {

    }

    void sendMessage(const oatpp::String& message, bool bBinary = false);
  /**
   * Called on "ping" frame.
   */
  CoroutineStarter onPing(const std::shared_ptr<AsyncWebSocket>& socket, const oatpp::String& message) override;

  /**
   * Called on "pong" frame
   */
  CoroutineStarter onPong(const std::shared_ptr<AsyncWebSocket>& socket, const oatpp::String& message) override;

  /**
   * Called on "close" frame
   */
  CoroutineStarter onClose(const std::shared_ptr<AsyncWebSocket>& socket, v_uint16 code, const oatpp::String& message) override;

  /**
   * Called on each message frame. After the last message will be called once-again with size == 0 to designate end of the message.
   */
  CoroutineStarter readMessage(const std::shared_ptr<AsyncWebSocket>& socket, v_uint8 opcode, p_char8 data, oatpp::v_io_size size) override;

};

/**
 * Listener on new WebSocket connections.
 */
class WSInstanceListener : public oatpp::websocket::AsyncConnectionHandler::SocketInstanceListener {
private:
  static constexpr const char* TAG = "Server_WSInstanceListener";
public:


  /**
   * Counter for connected clients.
   */
  static std::atomic<v_int32> SOCKETS;

  QList<std::shared_ptr<WSListener::AsyncWebSocket>> m_connectSockets;
public:

  /**
   *  Called when socket is created
   */
  void onAfterCreate_NonBlocking(const std::shared_ptr<WSListener::AsyncWebSocket>& socket, const std::shared_ptr<const ParameterMap>& params) override;

  /**
   *  Called before socket instance is destroyed.
   */
  void onBeforeDestroy_NonBlocking(const std::shared_ptr<WSListener::AsyncWebSocket>& socket) override;

  void transmitData(const unsigned char *pData, uint32_t iLen, bool bBinary = false);

};

#endif // WSListener_hpp
