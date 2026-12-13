#!/usr/bin/env node
import { connect } from "node:net";

const schema = "common-agent.browser.v1";
const fail = (code, commandId = "invalid", outcomeUnknown = false) => ({
  schema, commandId, status: "failed", error: { code, retryable: false, outcomeUnknown },
});

function inputFailure(diagnostic, error) {
  const result = fail("invalid_command");
  result.error.diagnostic = {
    ...diagnostic,
    ...(error ? {
      exceptionName: ["Error", "SyntaxError", "TypeError", "RangeError", "SystemError"].includes(error.name) ? error.name : "Error",
      exceptionCode: typeof error.code === "string" && /^(ERR_[A-Z0-9_]{1,60}|E[A-Z0-9_]{1,40})$/.test(error.code) ? error.code : undefined,
      errno: Number.isSafeInteger(error.errno) ? error.errno : undefined,
    } : {}),
  };
  return result;
}

export async function callCapcutBrowser(raw, env = process.env, diagnostic = { inputSource: "argument" }) {
  let command;
  try {
    diagnostic.stage = "input_size";
    diagnostic.inputBytes = Buffer.byteLength(raw, "utf8");
    if (diagnostic.inputBytes > 64 * 1024) return inputFailure(diagnostic);
    diagnostic.hasUtf8Bom = typeof raw === "string" && raw.charCodeAt(0) === 0xfeff;
    diagnostic.stage = "json_parse";
    command = JSON.parse(diagnostic.hasUtf8Bom ? raw.slice(1) : raw);
  } catch (error) { return inputFailure(diagnostic, error); }
  diagnostic.stage = "ipc_setup";
  const endpoint = env.COMMON_AGENT_BROWSER_ENDPOINT;
  const capability = env.COMMON_AGENT_BROWSER_CAPABILITY;
  if (!endpoint || !capability) {
    const reason = env.COMMON_AGENT_BROWSER_UNAVAILABLE_REASON;
    const result = fail(["network_permission_required", "authentication_required", "browser_not_authorized", "browser_run_unavailable"].includes(reason)
      ? reason : "runtime_unavailable", command?.commandId);
    if (reason === "network_permission_required") {
      result.error.message = "Request session network access with request_permissions, wait for approval, then retry this browser command. No browser action was executed.";
      result.error.permissionRequest = { tool: "request_permissions", arguments: { permissions: { network: { enabled: true } } } };
    }
    if (reason === "browser_run_unavailable") {
      result.error.message = "The client could not associate this command with an active task Run. No browser action was executed. Report this client task association error; it does not mean the managed browser is disabled or network permission is missing.";
    }
    return result;
  }
  if (!(endpoint.startsWith("\\\\.\\pipe\\capcut-browser-") || (process.platform !== "win32" && endpoint.startsWith("/")))) {
    return fail("invalid_endpoint", command?.commandId);
  }
  return new Promise((resolve) => {
    const socket = connect(endpoint);
    const chunks = [];
    let bytes = 0;
    let settled = false;
    let sent = false;
    const finish = (result) => {
      if (settled) return;
      settled = true;
      socket.destroy();
      resolve(result);
    };
    socket.setTimeout(75_000, () => finish(fail("timeout", command?.commandId, sent)));
    socket.once("connect", () => {
      sent = true;
      socket.write(`${JSON.stringify({ schema, capability, command })}\n`);
    });
    socket.on("data", (chunk) => {
      bytes += chunk.length;
      if (bytes > 256 * 1024) { finish(fail("output_limit", command?.commandId, sent)); return; }
      chunks.push(chunk);
      if (!chunk.includes(10)) return;
      try {
        const result = JSON.parse(Buffer.concat(chunks).toString("utf8"));
        finish(result?.schema === schema ? result : fail("invalid_response", command?.commandId, sent));
      } catch { finish(fail("invalid_response", command?.commandId, sent)); }
    });
    socket.once("error", () => finish(fail("connection_lost", command?.commandId, sent)));
    socket.once("close", () => finish(fail("connection_lost", command?.commandId, sent)));
  });
}

if (process.argv[1] && import.meta.url === (await import("node:url")).pathToFileURL(process.argv[1]).href) {
  const argv = process.argv.slice(2);
  if (argv.length === 1 && argv[0] === "--help") {
    process.stdout.write('capcut-browser \'{"commandId":"open-1","action":"open","args":["https://example.com"]}\'\n');
    process.stdout.write("capcut-browser --stdin  (one UTF-8 JSON request from standard input)\n");
  } else {
    let result;
    const diagnostic = {
      stage: "arguments", inputSource: argv.length === 1 && argv[0] === "--stdin" ? "stdin" : "argument",
      argumentCount: argv.length,
    };
    try {
      let raw = argv[0];
      if (argv.length === 1 && raw === "--stdin") {
        diagnostic.stage = "stdin_read";
        diagnostic.stdinBytes = 0;
        diagnostic.stdinChunkCount = 0;
        diagnostic.stdinIsTTY = Boolean(process.stdin.isTTY);
        const chunks = [];
        for await (const chunk of process.stdin) {
          diagnostic.stdinBytes += chunk.length;
          diagnostic.stdinChunkCount++;
          if (diagnostic.stdinBytes > 64 * 1024) {
            diagnostic.stage = "stdin_limit";
            throw new Error("input_limit");
          }
          chunks.push(chunk);
        }
        diagnostic.stage = "stdin_decode";
        raw = Buffer.concat(chunks).toString("utf8");
      }
      result = argv.length === 1 ? await callCapcutBrowser(raw, process.env, diagnostic) : inputFailure(diagnostic);
    } catch (error) { result = inputFailure(diagnostic, error); }
    process.stdout.write(`${JSON.stringify(result)}\n`);
    process.exitCode = result.status === "failed" ? 1 : 0;
  }
}
