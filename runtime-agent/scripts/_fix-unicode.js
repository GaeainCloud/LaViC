import { readFileSync, writeFileSync } from "fs";

let c = readFileSync("src/api/http/command-center-page.ts", "utf8");

// Replace literal \uXXXX strings with actual Unicode characters
c = c.replace(/\\u([0-9a-fA-F]{4})/g, (_, hex) =>
  String.fromCharCode(parseInt(hex, 16)),
);

writeFileSync("src/api/http/command-center-page.ts", c);
console.log("Fixed all \\u escapes.");
