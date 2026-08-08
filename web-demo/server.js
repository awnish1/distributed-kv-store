const http = require("http");
const net = require("net");
const fs = require("fs");
const path = require("path");

const PORT = Number(process.env.PORT || 3000);
const KV_PORTS = [5001, 5002, 5003];
const DATABASE_FILES = KV_PORTS.map((port) => `database${port}.txt`);

function hashKey(key) {
  let hash = 0;

  for (let i = 0; i < key.length; i += 1) {
    hash = (hash * 31 + key.charCodeAt(i)) >>> 0;
  }

  return hash;
}

function getServerPort(key) {
  return KV_PORTS[hashKey(key) % KV_PORTS.length];
}

function getReplicaPort(primaryPort) {
  if (primaryPort === 5001) return 5002;
  if (primaryPort === 5002) return 5003;
  return 5001;
}

function sendToKvServer(command, port) {
  return new Promise((resolve, reject) => {
    const socket = net.createConnection({ host: "127.0.0.1", port }, () => {
      socket.write(command);
    });

    socket.setTimeout(2500);

    socket.on("data", (data) => {
      resolve(data.toString());
      socket.end();
    });

    socket.on("timeout", () => {
      socket.destroy();
      reject(new Error(`Server ${port} timed out`));
    });

    socket.on("error", () => {
      reject(new Error(`Server ${port} is unavailable`));
    });
  });
}

async function runCommand(command) {
  const parts = command.trim().split(/\s+/);
  const operation = (parts[0] || "").toUpperCase();
  const key = parts[1];

  if (!operation) {
    return { response: "Enter a command first.", routedTo: null };
  }

  if (["SET", "GET", "DELETE", "EXISTS"].includes(operation)) {
    if (!key) {
      return { response: `${operation} requires a key.`, routedTo: null };
    }

    const primaryPort = getServerPort(key);

    try {
      const response = await sendToKvServer(command, primaryPort);
      return { response, routedTo: primaryPort };
    } catch (error) {
      if (operation !== "GET") {
        return { response: error.message, routedTo: primaryPort };
      }

      const replicaPort = getReplicaPort(primaryPort);

      try {
        const response = await sendToKvServer(command, replicaPort);
        return {
          response: `Primary ${primaryPort} unavailable. Replica ${replicaPort} replied: ${response}`,
          routedTo: replicaPort,
        };
      } catch {
        return {
          response: `Primary ${primaryPort} and replica ${replicaPort} are unavailable.`,
          routedTo: null,
        };
      }
    }
  }

  if (["COUNT", "KEYS", "CLEAR"].includes(operation)) {
    const results = await Promise.allSettled(
      KV_PORTS.map(async (port) => {
        const response = await sendToKvServer(command, port);
        return { port, response };
      })
    );

    const successful = results
      .filter((result) => result.status === "fulfilled")
      .map((result) => result.value);

    if (operation === "COUNT") {
      const total = successful.reduce((sum, item) => sum + Number(item.response || 0), 0);
      return { response: String(total), routedTo: "all servers" };
    }

    if (operation === "KEYS") {
      const keys = new Set();

      successful.forEach((item) => {
        item.response
          .split("\n")
          .map((line) => line.trim())
          .filter((line) => line && line !== "No Keys Found")
          .forEach((line) => keys.add(line));
      });

      return {
        response: keys.size ? Array.from(keys).join("\n") : "No Keys Found",
        routedTo: "all servers",
      };
    }

    const ok = successful.length === KV_PORTS.length && successful.every((item) => item.response === "OK");
    return { response: ok ? "OK" : "Some servers did not clear successfully.", routedTo: "all servers" };
  }

  return { response: "Invalid command.", routedTo: null };
}

function sendJson(res, status, body) {
  res.writeHead(status, { "Content-Type": "application/json" });
  res.end(JSON.stringify(body));
}

function readDatabaseFiles() {
  return DATABASE_FILES.map((filename) => {
    const filePath = path.join(__dirname, "..", "server", filename);

    try {
      return {
        filename,
        content: fs.readFileSync(filePath, "utf8") || "(empty)",
      };
    } catch (error) {
      return {
        filename,
        content: `(unavailable: ${error.message})`,
      };
    }
  });
}

const server = http.createServer((req, res) => {
  if (req.method === "GET" && req.url === "/") {
    const html = fs.readFileSync(path.join(__dirname, "public", "index.html"), "utf8");
    res.writeHead(200, { "Content-Type": "text/html" });
    res.end(html);
    return;
  }

  if (req.method === "GET" && req.url === "/api/files") {
    sendJson(res, 200, { files: readDatabaseFiles() });
    return;
  }

  if (req.method === "POST" && req.url === "/api/command") {
    let body = "";

    req.on("data", (chunk) => {
      body += chunk;
    });

    req.on("end", async () => {
      try {
        const payload = JSON.parse(body || "{}");
        const result = await runCommand(String(payload.command || ""));
        sendJson(res, 200, result);
      } catch (error) {
        sendJson(res, 500, { response: error.message, routedTo: null });
      }
    });

    return;
  }

  sendJson(res, 404, { response: "Not found", routedTo: null });
});

server.listen(PORT, () => {
  console.log(`Web demo running at http://localhost:${PORT}`);
});
