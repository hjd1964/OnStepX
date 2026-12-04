// -----------------------------------------------------------------------------------
// Web server

#include "WebServer.h"
#include "../../tasks/OnTask.h"

#if OPERATIONAL_MODE >= ETHERNET_FIRST && OPERATIONAL_MODE <= ETHERNET_LAST && WEB_SERVER != OFF

  static int hexDigit(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
  }

  // Decode form components only after separating the raw name/value pairs.
  static void decodeForm(String &value) {
    unsigned int length = value.length();
    unsigned int out = 0;
    for (unsigned int i = 0; i < length; i++) {
      char c = value[i];
      if (c == '+') c = ' '; else
      if (c == '%' && i + 2 < length) {
        int high = hexDigit(value[i + 1]);
        int low = hexDigit(value[i + 2]);
        // Leave malformed escapes and NUL literal; callers also use C strings.
        if (high >= 0 && low >= 0 && (high != 0 || low != 0)) {
          c = (char)(high*16 + low);
          i += 2;
        }
      }
      value[out++] = c;
    }
    value.remove(out);
  }

  void WebServer::begin(long port, long timeToClose, bool autoReset) {
    // Keep the requested listener configuration while waiting for an address.
    this->port = port;
    this->timeToClose = timeToClose;
    this->autoReset = autoReset;
    if (webServer == NULL) {
      if (!ethernetManager.init()) {
        DLF("WRN: WebServer, failed to start Ethernet");
        return;
      }

      if (!ethernetManager.isReady()) return;

      webServer = new EthernetServer(port);
      if (webServer == nullptr) { DLF("ERR: WebServer, couldn't allocate Ethernet server!"); return; }
      webServer->begin();
      Ethernet.setRetransmissionCount(8);
      Ethernet.setRetransmissionTimeout(25);
      VF("MSG: Ethernet, started web server on port "); VL(port);
    }
  }

  void WebServer::handleClient() {
    if (webServer == nullptr && port >= 0 && ethernetManager.isReady()) begin(port, timeToClose, autoReset);
    if (webServer == nullptr) return;
    client = webServer->available();

    if (client) {
      WLF("--------------------------------------------------");
      WF("MSG: Webserver, new client socket "); WL(client.getSocketNumber());

      parameter_count = 0;
      String line = "";
      int currentSection = 1;
      int bodyLength = -1;
      bool requestComplete = false;
      int handler_number = -1;
      lastMethod = HTTP_UNKNOWN;

      unsigned long to = millis() + WEB_SOCKET_TIMEOUT;
      while (client.connected() && (long)(millis() - to) < 0 && currentSection <= 2) {
        if (client.available()) {
          // read in a char
          char c = client.read();

          // Read the complete form body before parsing any of its parameters.
          if (currentSection == 2) {
            line += c;
            if ((int)line.length() == bodyLength) {
              if (handler_number >= 0) {
                if (lastMethod == HTTP_PUT) processPut(&line); else
                if (lastMethod == HTTP_POST) processPost(&line);
              }
              requestComplete = true;
              break;
            }
            continue;
          }

          if (c == '\r') continue;
          if (line.length() >= 1024) break;
          line += c;
          if (c != '\n') continue;

          // Recognize an exact method only on the first request line.
          if (lastMethod == HTTP_UNKNOWN) {
            if (line.startsWith("GET ")) {
              lastMethod = HTTP_GET;
              line = line.substring(4);
            } else if (line.startsWith("POST ")) {
              lastMethod = HTTP_POST;
              line = line.substring(5);
            } else if (line.startsWith("PUT ")) {
              lastMethod = HTTP_PUT;
              line = line.substring(4);
            } else break;

            handler_number = getHandler(&line);
            if (lastMethod == HTTP_GET) {
              if (handler_number >= 0) processGet(&line);
            }
            if (lastMethod == HTTP_PUT && handler_number >= 0) processPut(&line);
            line = "";
            continue;
          }

          // Missing Content-Length means an empty body.
          if (line.equals("\n")) {
            line = "";
            currentSection = 2;
            if (bodyLength <= 0) { requestComplete = true; break; }
            continue;
          }

          // scan the header
          if (currentSection == 1) {
            if (line.substring(0, 15).equalsIgnoreCase("Content-Length:")) {
              String value = line.substring(15);
              value.trim();
              if (value.length() == 0) break;
              int size = 0;
              for (unsigned int i = 0; i < value.length(); i++) {
                if (value[i] < '0' || value[i] > '9') { size = -1; break; }
                size = size*10 + value[i] - '0';
                if (size > 1024) { size = -1; break; }
              }
              if (size < 0 || (bodyLength >= 0 && bodyLength != size)) break;
              bodyLength = size;
            } else if (line.substring(0, 18).equalsIgnoreCase("Transfer-Encoding:")) {
              break; // only Content-Length framing is supported
            }
            if (line.substring(0, 18).equalsIgnoreCase("If-Modified-Since:")) modifiedSinceFound = true;
          }

          line = "";
        }
        Y;
      }

      // Incomplete or invalid requests must not run an action handler.
      if (!requestComplete) {
        setContentLength(0);
        send(400, "text/plain");
      }

      // process a complete request
      bool handlerFound = false;
      if (requestComplete && handler_number >= 0) {
        if (handlers[handler_number] != NULL) {
          WF("MSG: Webserver, running handler# "); WL(handler_number);
          (*handlers[handler_number])();
          handlerFound = true;
        }
      }

      // handle page not found
      if (requestComplete && !handlerFound && notFoundHandler != NULL) {
        WLF("MSG: Webserver, didn't find handler");
        (*notFoundHandler)();
      }

      // port timeout to close
      tasks.yield(timeToClose);

      // make sure everything is sent
      client.flush();

      // close the connection:
      client.stop();

      // reset the webserver if requested
      if (autoReset) webServer->begin();

      modifiedSinceFound = false;
  
      WL("MSG: Webserver, client disconnected");
    }
  }

  int WebServer::getHandler(String* line) {
    // The protocol follows a space; HTTP/ can also occur inside the URL.
    int url_end = line->indexOf(" HTTP/");
    if (url_end <= 0) return -1;

    WF("MSG: Webserver, checking handler for ");

    // isolate the content
    *line = line->substring(0, url_end);
    int url_start = 0;
    int url_end2 = line->indexOf('?');
    if (url_end2 > 0) url_end = url_end2;
    requestedHandler = line->substring(url_start, url_end);
    *line = line->substring(url_end);
    requestedHandler.trim();
    if (requestedHandler.length() == 0) requestedHandler = "/";
    WF("["); W(requestedHandler); WL("]");

    for (int i = 0; i < handler_count; i++) {
      if (requestedHandler.equals(handlers_fn[i])) {
        WF("MSG: Webserver, found handler# "); WL(i);
        return i;
      }
    }
    return -1;
  }

  void WebServer::processGet(String* line) {
    WLF("MSG: Webserver, checking header GET parameters");

    if (line->equals(EmptyStr)) { WLF("MSG: Webserver, GET empty"); return; }

    // isolate any parameters, get their values
    // look for form "?a=1&" or "&a=1"
    while ((*line)[0] == '?' || (*line)[0] == '&') {
      *line = line->substring(1);
      int j1 = line->indexOf('&');
      if (j1 == -1) j1 = line->length();
      int j = line->indexOf('=');
      if (j == -1 || j > j1) j = j1;
      String thisArg = line->substring(0, j);
      String thisVal = j < j1 ? line->substring(j + 1, j1) : String("");
      decodeForm(thisArg);
      if (thisArg != "") {
        if (++parameter_count > PARAMETER_COUNT_MAX) parameter_count = PARAMETER_COUNT_MAX;
        parameters[parameter_count - 1] = thisArg;
        thisVal.trim();
        decodeForm(thisVal);
        values[parameter_count - 1] = thisVal;
      }
      if ((int)line->length() > j1) *line = line->substring(j1); else *line = "";

      WF("MSG: Webserver, found "); W(thisArg); W(" = "); WL(thisVal);
    }
  }

  void WebServer::processPut(String* line) {
    WLF("MSG: Webserver, checking header PUT parameters");

    // make all tokens start with '&'
    *line = "&" + *line;

    if (line->equals("&")) { WLF("MSG: Webserver, PUT empty"); return; }

    // isolate any parameters, get their values
    // look for form "&a=1"
    while ((*line)[0] == '?' || (*line)[0] == '&') {
      *line = line->substring(1);
      int j1 = line->indexOf('&');
      if (j1 == -1) j1 = line->length();
      int j = line->indexOf('=');
      if (j == -1 || j > j1) j = j1;
      String thisArg = line->substring(0, j);
      if (thisArg.startsWith("?")) thisArg = thisArg.substring(1);
      String thisVal = j < j1 ? line->substring(j + 1, j1) : String("");
      decodeForm(thisArg);
      if (thisArg != "") {
        if (++parameter_count > PARAMETER_COUNT_MAX) parameter_count = PARAMETER_COUNT_MAX;
        parameters[parameter_count - 1] = thisArg;
        thisVal.trim();
        decodeForm(thisVal);
        values[parameter_count - 1] = thisVal;
      }
      if ((int)line->length() > j1) *line = line->substring(j1); else *line = "";

      WF("MSG: Webserver found "); W(thisArg); W(" = "); WL(thisVal);
    }
  }

  void WebServer::processPost(String* line) {
    WLF("MSG: Webserver, checking header POST parameters");

    // make all tokens start with '&'
    *line = "&" + *line;

    if (line->equals(EmptyStr)) { WLF("MSG: Webserver, POST empty"); return; }

    // isolate any parameters, get their values
    // look for form "&a=1"
    while ((*line)[0] == '&') {
      *line = line->substring(1);
      int j1 = line->indexOf('&');
      if (j1 == -1) j1 = line->length();
      int j = line->indexOf('=');
      if (j == -1 || j > j1) j = j1;
      String thisArg = line->substring(0, j);
      String thisVal = j < j1 ? line->substring(j + 1, j1) : String("");
      decodeForm(thisArg);
      if (thisArg != "") {
        if (++parameter_count > PARAMETER_COUNT_MAX) parameter_count = PARAMETER_COUNT_MAX;
        parameters[parameter_count - 1] = thisArg;
        decodeForm(thisVal);
        values[parameter_count - 1] = thisVal;
      }
      if ((int)line->length() > j1) *line = line->substring(j1); else *line = "";

      WF("MSG: Webserver, found "); W(thisArg); W(" = "); WL(thisVal);
    }
  }

  void WebServer::on(String fn, webFunction handler) {
    handler_count++; if (handler_count > WEB_HANDLER_COUNT_MAX) { handler_count = WEB_HANDLER_COUNT_MAX; return; }
    handlers[handler_count - 1] = handler;
    handlers_fn[handler_count - 1] = fn;
  }
  
  void WebServer::onNotFound(webFunction handler) {
    notFoundHandler = handler;
  }
  
  // get argument value by identifier
  String WebServer::arg(String id) {
    for (int i = 0; i < parameter_count; i++) {
      if (id == parameters[i]) return values[i];
    }
    return EmptyStr;
  }

  // get argument value by index
  String WebServer::arg(int i) {
    if (i >= 0 && i < parameter_count) {
      return values[i];
    } else return "";
  }
  
  // get argument identifier by index
  String WebServer::argName(int i) {
    if (i >= 0 && i < parameter_count) {
      return parameters[i];
    } else return EmptyStr;
  }
  
  // get arguments count
  int WebServer::args() {
    return parameter_count;
  }
  
  // check if argument exists
  bool WebServer::hasArg(String id) {
    for (int i = 0; i < parameter_count; i++) {
      if (id == parameters[i]) return true;
    }
    return false;
  }
  
  void WebServer::setContentLength(long length) {
    this->length = length;
  }

  void WebServer::setResponseHeader(const char* str) {
    if (!str) return;
    strcpy_P(responseHeader, str);
  }
  
  void WebServer::sendHeader(const char* key, const char* val, bool first) {
    String line = key;
    line.concat(": ");
    line.concat(val);
    line.concat("\r\n");
    if (first) header = line + header; else header.concat(line);
  }

  void WebServer::send(int code, const char* content_type, const String& content) {
    header = "HTTP/1.1 " + String(code) + " OK\r\n" + header;
    header += "Content-Type: "; header += content_type; header += "\r\n";
    if (length == CONTENT_LENGTH_UNKNOWN) {
      header += "Connection: close\r\n";
    } else {
      if (length == CONTENT_LENGTH_NOT_SET) length = content.length();
      header += "content-length: " + String(length) + "\r\n";
    }
    header += "\r\n";

    client.print(header);

    if (length) client.print(content);

    length = CONTENT_LENGTH_NOT_SET;
    header = "";
  }

  void WebServer::sendContent(String s) {
    client.print(s);
  }

  void WebServer::sendContent(const char * s) {
    client.print(s);
  }

  #if WEB_SERVER_DEFAULT_INSTANCE == ON
    WebServer www;
  #endif

#endif
