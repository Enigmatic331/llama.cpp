#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>

struct socket_t;
typedef std::shared_ptr<socket_t> socket_ptr;

static constexpr size_t MAX_CHUNK_SIZE = 1024ull * 1024ull * 1024ull; // 1 GiB
static constexpr size_t RPC_CONN_CAPS_SIZE = 24;

struct socket_t {
    ~socket_t();

    // learned from the server's HELLO: whether it keeps a local tensor cache (worth probing with a hash)
    bool peer_has_cache = false;

    bool send_data(const void * data, size_t size);
    bool recv_data(void * data, size_t size);

    socket_ptr accept();

    void get_caps(uint8_t * local_caps);
    void update_caps(const uint8_t * remote_caps);

    // zero-copy helpers, only meaningful when the connection was upgraded to RDMA (is_rdma())
    bool     is_rdma() const;
    void *   rdma_reg_mr(void * addr, size_t size);           // register for local send + remote write; nullptr if unavailable
    void     rdma_dereg_mr(void * mr);
    uint32_t rdma_mr_rkey(void * mr);                         // key the peer uses to RDMA-write into this region
    // write [local_addr, +size) of a registered local region into the peer's registered region at remote_addr, then signal imm
    bool     rdma_write_imm(void * local_mr, const void * local_addr, size_t size, uint64_t remote_addr, uint32_t rkey, uint32_t imm, bool wait = true);
    // wait for one posted RDMA write (use after rdma_write_imm(..., wait=false))
    bool     rdma_write_wait();
    // wait for one incoming RDMA write-with-immediate from the peer and return its immediate
    bool     rdma_wait_imm(uint32_t * imm);

    static socket_ptr create_server(const char * host, int port);
    static socket_ptr connect(const char * host, int port);

private:
    struct impl;
    explicit socket_t(std::unique_ptr<impl> p);
    std::unique_ptr<impl> pimpl;
};

bool rpc_transport_init();
void rpc_transport_shutdown();
