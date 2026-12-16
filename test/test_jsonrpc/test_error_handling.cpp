#include "test_jsonrpc_support.h"

class JsonRpcErrorHandlingTest : public JsonRpcFixture {};

TEST_F(JsonRpcErrorHandlingTest, ParsesErrorDetailsAndInvokesErrorCallbacks) {
  HttpClientStub::setResponse(
      200,
      R"({"jsonrpc":"2.0","error":{"code":-32601,"message":"Method not found","data":"custom error details"},"id":1})");
  auto request = client.jsonRpc("/rpc");
  request.method("unknownMethod").id(1);

  bool jsonRpcCallbackCalled = false;
  JsonRpcError capturedError;
  request.onJsonRpcError([&](const JsonRpcError& error) {
    jsonRpcCallbackCalled = true;
    capturedError = error;
  });

  bool errorCallbackCalled = false;
  request.onError([&](int code, const char* message) {
    errorCallbackCalled = true;
    EXPECT_EQ(code, -32601) << "onError receives the JSON-RPC method-not-found code";
    EXPECT_STREQ(message, "Method not found") << "onError receives the server error message";
  });

  JsonRpcError directError;
  int errorCode = 0;
  String errorMessage;
  String errorData;
  request.getError(&directError).getErrorCode(&errorCode).getErrorMessage(&errorMessage).getErrorData(&errorData);
  request.execute();

  EXPECT_TRUE(request.hasError()) << "JSON-RPC error marks the request as failed";
  EXPECT_TRUE(request.hasJsonRpcError()) << "JSON-RPC error is distinguished from HTTP errors";
  EXPECT_FALSE(request.isSuccess()) << "A request with a JSON-RPC error is not successful";
  EXPECT_TRUE(jsonRpcCallbackCalled) << "JSON-RPC error callback is invoked";
  EXPECT_TRUE(errorCallbackCalled) << "request error callback is invoked";

  EXPECT_EQ(capturedError.code, -32601) << "callback receives the JSON-RPC error code";
  EXPECT_STREQ(capturedError.message.c_str(), "Method not found") << "callback receives the JSON-RPC error message";
  EXPECT_STREQ(capturedError.data.c_str(), "custom error details") << "callback receives the error data";

  EXPECT_EQ(errorCode, -32601) << "getErrorCode target is populated";
  EXPECT_STREQ(errorMessage.c_str(), "Method not found") << "getErrorMessage target is populated";
  EXPECT_STREQ(errorData.c_str(), "custom error details") << "getErrorData target is populated";
  EXPECT_EQ(directError.code, -32601) << "getError target receives the parsed code";
}

TEST_F(JsonRpcErrorHandlingTest, ExposesStandardJsonRpcErrorCodes) {
  EXPECT_EQ(JSONRPC_PARSE_ERROR, -32700) << "standard parse error code";
  EXPECT_EQ(JSONRPC_INVALID_REQUEST, -32600) << "standard invalid request code";
  EXPECT_EQ(JSONRPC_METHOD_NOT_FOUND, -32601) << "standard method-not-found code";
  EXPECT_EQ(JSONRPC_INVALID_PARAMS, -32602) << "standard invalid params code";
  EXPECT_EQ(JSONRPC_INTERNAL_ERROR, -32603) << "standard internal error code";
  EXPECT_EQ(JSONRPC_SERVER_ERROR_START, -32099) << "reserved server error range start";
  EXPECT_EQ(JSONRPC_SERVER_ERROR_END, -32000) << "reserved server error range end";
}

TEST_F(JsonRpcErrorHandlingTest, InvokesRequestAndClientCallbacksForRpcAndHttpErrors) {
  HttpClientStub::setResponse(
      200,
      R"({"jsonrpc":"2.0","error":{"code":-32601,"message":"Method not found","data":"detailed context"},"id":5})");

  bool clientSuccessCalled = false;
  bool clientErrorCalled = false;
  bool clientResponseCalled = false;
  client.onSuccess([&](int) { clientSuccessCalled = true; });
  client.onError([&](int, const char*) { clientErrorCalled = true; });
  client.onResponse([&](int) { clientResponseCalled = true; });

  bool singleArgumentErrorCalled = false;
  bool requestResponseCalled = false;
  bool jsonRpcErrorCalled = false;
  JsonRpcError capturedError;
  auto request = client.jsonRpc("/rpc");
  request.method("nonExistent")
      .id(5)
      .onError([&](int) { singleArgumentErrorCalled = true; })
      .onResponse([&](int) { requestResponseCalled = true; })
      .onJsonRpcError([&](const JsonRpcError& error) {
        jsonRpcErrorCalled = true;
        capturedError = error;
      })
      .execute();

  EXPECT_TRUE(singleArgumentErrorCalled) << "single-argument request error callback runs";
  EXPECT_TRUE(requestResponseCalled) << "request response callback runs for a JSON-RPC error";
  EXPECT_TRUE(jsonRpcErrorCalled) << "JSON-RPC-specific error callback runs";
  EXPECT_EQ(capturedError.code, -32601) << "JSON-RPC callback captures the error code";
  EXPECT_STREQ(capturedError.message.c_str(), "Method not found") << "JSON-RPC callback captures the message";
  EXPECT_STREQ(capturedError.data.c_str(), "detailed context") << "JSON-RPC callback captures error data";
  EXPECT_EQ(request.getErrorCode(), -32601) << "request exposes the parsed error code";
  EXPECT_STREQ(request.getErrorMessage().c_str(), "Method not found") << "request exposes the parsed error message";
  EXPECT_STREQ(request.getErrorData().c_str(), "detailed context") << "request exposes the parsed error data";
  EXPECT_EQ(request.getError().code, -32601) << "request exposes the complete error structure";
  EXPECT_FALSE(clientSuccessCalled) << "client success callback does not run for a JSON-RPC error";
  EXPECT_TRUE(clientErrorCalled) << "client error callback runs for a JSON-RPC error";
  EXPECT_TRUE(clientResponseCalled) << "client response callback runs for a JSON-RPC error";

  // Client-level onError clears
  request.onError(static_cast<HttpResponseCallback>(nullptr));

  // Client-level callbacks on success
  HttpClientStub::reset();
  HttpClientStub::setResponse(200, R"({"jsonrpc":"2.0","result":"ok","id":1})");
  clientSuccessCalled = false;
  client.jsonRpc("/rpc").method("test").id(1).execute();
  EXPECT_TRUE(clientSuccessCalled) << "client success callback runs for a successful response";

  // Client-level callbacks on network HTTP failure
  HttpClientStub::reset();
  HttpClientStub::setResponse(-1, "");
  clientErrorCalled = false;
  bool requestHttpErrorCalled = false;
  client.jsonRpc("/rpc").method("test").onError([&](int, const char*) { requestHttpErrorCalled = true; }).execute();
  EXPECT_TRUE(clientErrorCalled) << "client error callback runs on HTTP transport failure";
  EXPECT_TRUE(requestHttpErrorCalled) << "request error callback runs on HTTP transport failure";
}

TEST_F(JsonRpcErrorHandlingTest, ParsesErrorTargetsAndStructuredErrorData) {
  HttpClientStub::setResponse(
      200, R"({"jsonrpc":"2.0","error":{"code":-32001,"message":"Failed","data":{"detail":"bad_data"}},"id":1})");
  JsonRpcError error;
  int code = 0;
  String message;
  String data;

  client.jsonRpc("/rpc")
      .method("complexErr")
      .id(1)
      .getError(&error)
      .getErrorCode(&code)
      .getErrorMessage(&message)
      .getErrorData(&data)
      .execute();

  EXPECT_EQ(code, -32001) << "error-code output binding is populated";
  EXPECT_STREQ(message.c_str(), "Failed") << "error-message output binding is populated";
  EXPECT_CONTAINS(data.str(), "bad_data") << "structured error data is preserved";
  EXPECT_EQ(error.code, -32001) << "error structure output binding is populated";
}
