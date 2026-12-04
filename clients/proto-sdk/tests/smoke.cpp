#include "nao/proto/client.h"
#include <chrono>
#include <condition_variable>
#include <cstdlib>
#include <iostream>
#include <mutex>
#include <thread>
int main()
{
    const char* user = std::getenv("NAO_TEST_USER");
    const char* password = std::getenv("NAO_TEST_PASSWORD");
    const char* device = std::getenv("NAO_TEST_DEVICE");
    if (!user || !password) { std::cerr << "set NAO_TEST_USER / NAO_TEST_PASSWORD\n"; return 2; }
    boost::asio::io_context io;
    std::thread ioThread([&io] { io.run(); });
    nao::proto::Client client(io, "127.0.0.1", 27008);
    std::mutex mutex; std::condition_variable cv; bool connected = false; bool done = false; int status = 0; std::string error;
    client.setStateCallback([&](bool ok, const std::string& why) { std::lock_guard<std::mutex> lock(mutex); connected = ok; if (!ok) error = why; cv.notify_all(); });
    client.start();
    { std::unique_lock<std::mutex> lock(mutex);
      if (!cv.wait_for(lock, std::chrono::seconds(5), [&] { return connected; })) { std::cerr << "connect timeout\n"; io.stop(); ioThread.join(); return 3; } }
    client.login(user, password, device ? device : "sdk-smoke",
                 [&](const nao::proto::ClientResponse& resp)
                 {
                     std::lock_guard<std::mutex> lock(mutex);
                     status = resp.status();
                     error = resp.error();
                     done = true;
                     cv.notify_all();
                 });
    { std::unique_lock<std::mutex> lock(mutex);
      if (!cv.wait_for(lock, std::chrono::seconds(10), [&] { return done; })) { std::cerr << "login timeout\n"; io.stop(); ioThread.join(); return 4; } }
    client.stop(); io.stop(); ioThread.join();
    std::cout << "status=" << status << " error=" << error << "\n";
    return status == 200 ? 0 : 5;
}
