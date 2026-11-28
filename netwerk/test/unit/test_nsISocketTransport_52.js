// The socket, transport and socket-service interfaces are declared as in
// Firefox 52; later declarations live on the nsI*153 twins, which the same
// objects implement.

"use strict";

const IIDS_52 = {
  nsITransport: "{2a8c6334-a5e6-4ec3-9865-1256541446fb}",
  nsISocketTransport: "{79221831-85e2-43a8-8152-05d77d6fde31}",
  nsISocketTransportService: "{ad56b25f-e6bb-4db3-9f7b-5b7db33fd2b1}",
  nsIRoutedSocketTransportService: "{c5204623-5b58-4a16-8b2e-67c34dd02e3f}",
  nsIServerSocket: "{7a9c39cb-a13f-4eef-9bdf-a74301628742}",
  nsITLSServerSocket: "{cc2c30f9-cfaa-4b8a-bd44-c24881981b74}",
  nsIUDPSocket: "{d423bf4e-4499-40cf-bc03-153e2bf206d1}",
  nsIStreamTransportService: "{5e0adf7d-9785-45c3-a193-04f25a75da8f}",
  nsISocketProvider: "{508d5469-9e1e-4a08-b5b0-7cfebba1e51a}",
};

add_task(function test_iids() {
  for (const [name, iid] of Object.entries(IIDS_52)) {
    Assert.equal(Ci[name].number, iid, name);
    Assert.ok(Ci[name + "153"], name + "153");
    Assert.notEqual(Ci[name + "153"].number, iid, name + "153");
  }
  Assert.equal(
    Ci.nsPISocketTransportService.number,
    "{18f73bf1-b35b-4b7b-aa9a-11bcbdbc389c}"
  );
  Assert.equal(Ci.nsIUDPMessage.number, "{afdc743f-9cc0-40d8-b442-695dc54bbb74}");
});

add_task(function test_constants() {
  // 52 status codes were failure codes; later ones are success codes.
  Assert.equal(Ci.nsITransport.STATUS_READING, 0x804b0008);
  Assert.equal(Ci.nsITransport.STATUS_WRITING, 0x804b0009);
  // nsITransport153 derives from nsITransport and shadows its constants.
  Assert.equal(Ci.nsITransport153.STATUS_READING, 0x4b0008);
  Assert.equal(Ci.nsITransport153.STATUS_WRITING, 0x4b0009);
  Assert.equal(Ci.nsITransport153.OPEN_BLOCKING, Ci.nsITransport.OPEN_BLOCKING);
  Assert.deepEqual(
    Object.keys(Ci.nsITransport153).filter(k => k == "STATUS_READING"),
    ["STATUS_READING"]
  );

  Assert.equal(Ci.nsISocketTransport.STATUS_CONNECTED_TO, 0x804b0004);
  Assert.equal(Ci.nsISocketTransport153.STATUS_CONNECTED_TO, 0x4b0004);
  Assert.equal(Ci.nsISocketTransport153.STATUS_READING, 0x4b0008);
  Assert.equal(Ci.nsISocketTransport.MITM_OK, 1 << 6);
  Assert.equal(Ci.nsISocketTransport.BE_CONSERVATIVE, 1 << 7);
  Assert.equal(Ci.nsISocketTransport153.BE_CONSERVATIVE, 1 << 6);
  Assert.ok(!("STATUS_TLS_HANDSHAKE_STARTING" in Ci.nsISocketTransport));

  Assert.equal(Ci.nsISocketProvider.MITM_OK, 1 << 3);
  Assert.equal(Ci.nsISocketProvider.BE_CONSERVATIVE, 1 << 4);
  Assert.equal(Ci.nsISocketProvider153.BE_CONSERVATIVE, 1 << 3);
});

add_task(function test_socket_transport() {
  const sts = Cc["@mozilla.org/network/socket-transport-service;1"].getService(
    Ci.nsISocketTransportService
  );
  Assert.ok(!("createTransport153" in sts));
  const transport = sts.createTransport([], 0, "127.0.0.1", 80, null);
  Assert.ok("networkInterfaceId" in transport);
  Assert.ok("securityInfo" in transport);
  Assert.ok(!("tlsSocketControl" in transport));
  Assert.ok(!("setLinger" in transport));
  Assert.ok(!("tlsFlags" in transport));
  Assert.equal(transport.host, "127.0.0.1");
  Assert.equal(transport.port, 80);
  Assert.equal(transport.securityInfo, null);

  const transport153 = transport.QueryInterface(Ci.nsISocketTransport153);
  Assert.ok("tlsSocketControl" in transport153);
  Assert.equal(transport153.tlsSocketControl, null);
  Assert.ok(!transport153.isAlive());
  transport.QueryInterface(Ci.nsITransport153);

  // connectionFlags keeps 52 bit values: 52 BE_CONSERVATIVE (1 << 7) is 153's
  // 1 << 6, 52 MITM_OK has no 153 meaning, the 153-only bits stay hidden.
  Assert.equal(Ci.nsISocketTransport.BE_CONSERVATIVE, 1 << 7);
  Assert.equal(Ci.nsISocketTransport.MITM_OK, 1 << 6);
  transport.connectionFlags =
    Ci.nsISocketTransport.BE_CONSERVATIVE | Ci.nsISocketTransport.DISABLE_IPV6;
  Assert.equal(
    transport153.connectionFlags153,
    Ci.nsISocketTransport153.BE_CONSERVATIVE |
      Ci.nsISocketTransport153.DISABLE_IPV6
  );
  transport153.connectionFlags153 |= Ci.nsISocketTransport153.DISABLE_TRR;
  Assert.equal(
    transport.connectionFlags,
    Ci.nsISocketTransport.BE_CONSERVATIVE | Ci.nsISocketTransport.DISABLE_IPV6
  );
  transport.connectionFlags = Ci.nsISocketTransport.MITM_OK;
  Assert.equal(transport.connectionFlags, 0);
  Assert.equal(
    transport153.connectionFlags153,
    Ci.nsISocketTransport153.DISABLE_TRR
  );

  const sts153 = sts.QueryInterface(Ci.nsISocketTransportService153);
  const other = sts153.createTransport153([], "127.0.0.1", 81, null, null);
  Assert.ok(other.QueryInterface(Ci.nsISocketTransport));
  Assert.equal(other.port, 81);

  sts.QueryInterface(Ci.nsIRoutedSocketTransportService);
  sts.QueryInterface(Ci.nsIRoutedSocketTransportService153);
});

add_task(function test_server_sockets() {
  const server = Cc["@mozilla.org/network/server-socket;1"].createInstance(
    Ci.nsIServerSocket
  );
  Assert.ok(!("initIPv6" in server));
  Assert.ok(!("initDualStack" in server));
  server.init(-1, true, -1);
  Assert.greater(server.port, 0);
  const server153 = server.QueryInterface(Ci.nsIServerSocket153);
  Assert.ok("initIPv6" in server153);
  server.close();

  const tls = Cc["@mozilla.org/network/tls-server-socket;1"].createInstance(
    Ci.nsITLSServerSocket
  );
  Assert.ok("setSessionCache" in tls);
  Assert.ok("setCipherSuites" in tls);
  tls.QueryInterface(Ci.nsITLSServerSocket153);
  tls.QueryInterface(Ci.nsIServerSocket153);
});

add_task(function test_udp_socket() {
  const udp = Cc["@mozilla.org/network/udp-socket;1"].createInstance(
    Ci.nsIUDPSocket
  );
  Assert.ok("send" in udp);
  Assert.ok(!("send153" in udp));
  Assert.ok(!("sendWithAddr153" in udp));
  udp.init(-1, true, Services.scriptSecurityManager.getSystemPrincipal());
  // 52 form: buffer plus length.
  const data = [104, 105];
  Assert.equal(
    udp.send("127.0.0.1", udp.port, data, data.length),
    data.length
  );
  const udp153 = udp.QueryInterface(Ci.nsIUDPSocket153);
  Assert.ok("send153" in udp153);
  Assert.equal(udp153.send153("127.0.0.1", udp.port, data), data.length);
  udp.close();
});

function stringStream(data) {
  const s = Cc["@mozilla.org/io/string-input-stream;1"].createInstance(
    Ci.nsIStringInputStream
  );
  s.setData(data, -1);
  return s;
}

// The transport fills a blocking pipe from a background thread, so read with
// blocking reads until the copy closes the pipe (available() may still be 0).
function readAll(stream) {
  const bis = Cc["@mozilla.org/binaryinputstream;1"].createInstance(
    Ci.nsIBinaryInputStream
  );
  bis.setInputStream(stream);
  let result = "";
  for (;;) {
    try {
      result += bis.readBytes(1);
    } catch (e) {
      Assert.equal(e.result, Cr.NS_ERROR_FAILURE, "stopped at end of stream");
      return result;
    }
  }
}

add_task(function test_stream_transport_service() {
  const sts = Cc[
    "@mozilla.org/network/stream-transport-service;1"
  ].getService(Ci.nsIStreamTransportService);
  Assert.ok("createOutputTransport" in sts);
  Assert.ok(!("createInputTransport153" in sts));

  // 52 offset and limit.
  const transport = sts.createInputTransport(
    stringStream("hello world"),
    6,
    5,
    true
  );
  const input = transport.openInputStream(Ci.nsITransport.OPEN_BLOCKING, 0, 0);
  Assert.equal(readAll(input), "world");

  const sts153 = sts.QueryInterface(Ci.nsIStreamTransportService153);
  const transport153 = sts153.createInputTransport153(
    stringStream("hello"),
    true
  );
  const input153 = transport153.openInputStream(
    Ci.nsITransport.OPEN_BLOCKING,
    0,
    0
  );
  Assert.equal(readAll(input153), "hello");
});

add_task(async function test_52_sink_sees_52_status() {
  const sts = Cc[
    "@mozilla.org/network/stream-transport-service;1"
  ].getService(Ci.nsIStreamTransportService);
  const transport = sts.createInputTransport(
    stringStream("hello"),
    -1,
    -1,
    true
  );
  const status = await new Promise(resolve => {
    transport.setEventSink(
      {
        QueryInterface: ChromeUtils.generateQI(["nsITransportEventSink"]),
        onTransportStatus(aTransport, aStatus) {
          resolve(aStatus);
        },
      },
      Services.tm.currentThread
    );
    transport.openInputStream(Ci.nsITransport.OPEN_BLOCKING, 0, 0);
  });
  Assert.equal(status, Ci.nsITransport.STATUS_READING);
  Assert.equal(status, 0x804b0008);
});
