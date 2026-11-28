/**
 * Send HTTP requests and notify the parent about their channelId
 */
/* global NetUtil, ChannelListener */

let shouldQuit = false;

function run_test() {
  // keep the event loop busy and the test alive until a "finish" command
  // is issued by parent
  do_timeout(100, function keepAlive() {
    if (!shouldQuit) {
      do_timeout(100, keepAlive);
    }
  });
}

function makeRequest(uri) {
  let requestChannel = NetUtil.newChannel({
    uri,
    loadUsingSystemPrincipal: true,
  });
  requestChannel.QueryInterface(Ci.nsIChannel153).asyncOpen153(new ChannelListener(checkResponse, requestChannel));
  requestChannel.QueryInterface(Ci.nsIIdentChannel);
  dump(
    `Child opened request: ${uri}, channelId=${requestChannel.channelId153}\n`
  );
}

function checkResponse(request, buffer, requestChannel) {
  // notify the parent process about the original request channel
  requestChannel.QueryInterface(Ci.nsIIdentChannel);
  do_send_remote_message(`request:${requestChannel.channelId153}`);

  // the response channel can be different (if it was redirected)
  let responseChannel = request.QueryInterface(Ci.nsIHttpChannel);

  let uri = responseChannel.URI.spec;
  let origUri = responseChannel.originalURI.spec;
  let id = responseChannel.QueryInterface(Ci.nsIIdentChannel).channelId153;
  dump(`Child got response to: ${uri} (orig=${origUri}), channelId=${id}\n`);

  // notify the parent process about this channel's ID
  do_send_remote_message(`response:${id}`);
}

function finish() {
  shouldQuit = true;
}
