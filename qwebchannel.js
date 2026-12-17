/*
 * Small Qt 6-compatible QWebChannel transport for this embedded interface.
 * Uses the standard Qt WebChannel JSON protocol.
 */
(function () {
  "use strict";

  var QWebChannel = function (transport, callback) {
    var channel = this;
    channel.transports = [];
    channel.objects = {};
    channel.execCallbacks = {};
    channel.execId = 0;

    channel.exec = function (data, responseCallback) {
      if (typeof data === "string") data = JSON.parse(data);
      if (!data) data = {};
      if (responseCallback) {
        if (typeof responseCallback !== "function") responseCallback = null;
        channel.execId += 1;
        channel.execCallbacks[channel.execId] = responseCallback;
        data.id = channel.execId;
      }
      transport.send(JSON.stringify(data));
    };

    transport.onmessage = function (message) {
      var data = JSON.parse(message.data);
      if (data.id !== undefined && channel.execCallbacks[data.id]) {
        channel.execCallbacks[data.id](data.data);
        delete channel.execCallbacks[data.id];
        return;
      }
      if (data.type === 5 && data.object) {
        var object = channel.objects[data.object];
        if (object) {
          data.data.forEach(function (propertyUpdate) {
            object[propertyUpdate.name] = propertyUpdate.value;
          });
        }
      }
      if (data.type === 6 && data.object) {
        var target = channel.objects[data.object];
        if (target && target.__signals && target.__signals[data.method]) {
          target.__signals[data.method].forEach(function (handler) {
            handler.apply(target, data.args || []);
          });
        }
      }
    };

    function addObject(name, meta) {
      var object = {};
      object.__signals = {};

      (meta.methods || []).forEach(function (method) {
        object[method] = function () {
          var args = Array.prototype.slice.call(arguments);
          return new Promise(function (resolve) {
            channel.exec({
              type: 4,
              object: name,
              method: method,
              args: args
            }, resolve);
          });
        };
      });

      (meta.signals || []).forEach(function (signal) {
        object[signal] = {
          connect: function (callback) {
            object.__signals[signal] = object.__signals[signal] || [];
            object.__signals[signal].push(callback);
          },
          disconnect: function (callback) {
            if (!object.__signals[signal]) return;
            object.__signals[signal] =
              object.__signals[signal].filter(function (item) { return item !== callback; });
          }
        };
      });

      (meta.properties || []).forEach(function (property) {
        Object.defineProperty(object, property.name, {
          configurable: true,
          enumerable: true,
          get: function () { return property.value; },
          set: function () {}
        });
      });

      channel.objects[name] = object;
    }

    channel.exec({ type: 1, data: [] }, function (message) {
      if (message.objects) {
        Object.keys(message.objects).forEach(function (name) {
          addObject(name, message.objects[name]);
        });
      }
      if (callback) callback(channel);
    });
  };

  window.QWebChannel = QWebChannel;
})();
