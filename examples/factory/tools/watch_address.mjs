// The address of the watch, simulator or mock that a script works with, as its arguments give it. Without one the script
// ends here: a usual port may belong to another session, whose card and settings it would change.
export function addressFrom(args, name = '--url') {
  const at = args.indexOf(name);
  const address = at < 0 ? '' : args[at + 1] ?? '';
  if (/^https?:\/\/[^/]/.test(address) && URL.canParse(address)) return address.replace(/\/$/, '');
  console.error(`pass ${name} <address>, such as ${name} http://localhost:8285: there is no default, as it may belong to another session`);
  process.exit(2);
}
