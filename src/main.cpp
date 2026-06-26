#include <boost/asio.hpp>

#include <array>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <string>
#include <utility>

namespace asio = boost::asio;
using boost::system::error_code;
using tcp = asio::ip::tcp;

namespace {

constexpr std::size_t BufferSize = 64 * 1024;

void log_info(const std::string& message) {
    std::cout << "[info] " << message << std::endl;
}

void log_error(const std::string& message, const error_code& ec) {
    if (ec == asio::error::operation_aborted || ec == asio::error::eof) {
        return;
    }
    std::cerr << "[error] " << message << ": " << ec.message() << std::endl;
}

class ProxySession final : public std::enable_shared_from_this<ProxySession> {
public:
    ProxySession(tcp::socket client_socket, asio::io_context& io_context, std::string target_host, std::string target_port)
        : client_socket_(std::move(client_socket)), upstream_socket_(io_context), resolver_(io_context),
          target_host_(std::move(target_host)), target_port_(std::move(target_port)) {}

    void start() {
        log_info("client connected: " + endpoint_to_string(client_socket_));
        auto self = shared_from_this();
        resolver_.async_resolve(target_host_, target_port_, [self](const error_code& ec, tcp::resolver::results_type endpoints) {
            if (ec) {
                log_error("resolve target", ec);
                self->close();
                return;
            }
            asio::async_connect(self->upstream_socket_, endpoints, [self](const error_code& connect_ec, const tcp::endpoint& endpoint) {
                if (connect_ec) {
                    log_error("connect upstream", connect_ec);
                    self->close();
                    return;
                }
                log_info("connected upstream: " + endpoint.address().to_string() + ":" + std::to_string(endpoint.port()));
                self->relay_client_to_upstream();
                self->relay_upstream_to_client();
            });
        });
    }

private:
    static std::string endpoint_to_string(const tcp::socket& socket) {
        error_code ec;
        const auto endpoint = socket.remote_endpoint(ec);
        if (ec) {
            return "unknown";
        }
        return endpoint.address().to_string() + ":" + std::to_string(endpoint.port());
    }

    void relay_client_to_upstream() {
        auto self = shared_from_this();
        client_socket_.async_read_some(asio::buffer(client_to_upstream_buffer_), [self](const error_code& ec, std::size_t bytes_read) {
            if (ec) {
                self->close();
                return;
            }
            asio::async_write(self->upstream_socket_, asio::buffer(self->client_to_upstream_buffer_.data(), bytes_read),
                [self](const error_code& write_ec, std::size_t) {
                    if (write_ec) {
                        self->close();
                        return;
                    }
                    self->relay_client_to_upstream();
                });
        });
    }

    void relay_upstream_to_client() {
        auto self = shared_from_this();
        upstream_socket_.async_read_some(asio::buffer(upstream_to_client_buffer_), [self](const error_code& ec, std::size_t bytes_read) {
            if (ec) {
                self->close();
                return;
            }
            asio::async_write(self->client_socket_, asio::buffer(self->upstream_to_client_buffer_.data(), bytes_read),
                [self](const error_code& write_ec, std::size_t) {
                    if (write_ec) {
                        self->close();
                        return;
                    }
                    self->relay_upstream_to_client();
                });
        });
    }

    void close() {
        error_code ignored;
        client_socket_.shutdown(tcp::socket::shutdown_both, ignored);
        client_socket_.close(ignored);
        upstream_socket_.shutdown(tcp::socket::shutdown_both, ignored);
        upstream_socket_.close(ignored);
    }

    tcp::socket client_socket_;
    tcp::socket upstream_socket_;
    tcp::resolver resolver_;
    std::string target_host_;
    std::string target_port_;
    std::array<char, BufferSize> client_to_upstream_buffer_{};
    std::array<char, BufferSize> upstream_to_client_buffer_{};
};

class TcpProxyServer final {
public:
    TcpProxyServer(asio::io_context& io_context, const std::string& listen_host, unsigned short listen_port, std::string target_host, std::string target_port)
        : io_context_(io_context), acceptor_(io_context), target_host_(std::move(target_host)), target_port_(std::move(target_port)) {
        const auto listen_address = asio::ip::make_address(listen_host);
        const tcp::endpoint listen_endpoint(listen_address, listen_port);
        acceptor_.open(listen_endpoint.protocol());
        acceptor_.set_option(tcp::acceptor::reuse_address(true));
        acceptor_.bind(listen_endpoint);
        acceptor_.listen(asio::socket_base::max_listen_connections);
        log_info("listening on " + listen_host + ":" + std::to_string(listen_port));
        log_info("forwarding to " + target_host_ + ":" + target_port_);
    }

    void start() { accept_next(); }

private:
    void accept_next() {
        acceptor_.async_accept([this](const error_code& ec, tcp::socket client_socket) {
            if (ec) {
                log_error("accept client", ec);
            } else {
                std::make_shared<ProxySession>(std::move(client_socket), io_context_, target_host_, target_port_)->start();
            }
            accept_next();
        });
    }

    asio::io_context& io_context_;
    tcp::acceptor acceptor_;
    std::string target_host_;
    std::string target_port_;
};

void print_usage(const char* program_name) {
    std::cerr << "Usage:\n  " << program_name << " <listen_host> <listen_port> <target_host> <target_port>\n\n"
              << "Example:\n  " << program_name << " 127.0.0.1 9000 127.0.0.1 8000\n";
}

unsigned short parse_port(const std::string& value) {
    const auto port_number = std::stoi(value);
    if (port_number <= 0 || port_number > 65535) {
        throw std::out_of_range("port must be between 1 and 65535");
    }
    return static_cast<unsigned short>(port_number);
}

} // namespace

int main(int argc, char* argv[]) {
    if (argc != 5) {
        print_usage(argv[0]);
        return EXIT_FAILURE;
    }
    try {
        const std::string listen_host = argv[1];
        const auto listen_port = parse_port(argv[2]);
        const std::string target_host = argv[3];
        const std::string target_port = argv[4];
        asio::io_context io_context;
        TcpProxyServer server(io_context, listen_host, listen_port, target_host, target_port);
        server.start();
        io_context.run();
    } catch (const std::exception& ex) {
        std::cerr << "Fatal error: " << ex.what() << std::endl;
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}
