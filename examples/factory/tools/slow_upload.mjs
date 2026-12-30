// An upload that a test can stop half way: for what the watch does while a file is written to it.
import { request } from 'node:http';

// Sends half of /sd/slow.txt, and the rest when it is told to: finish() returns the status of the answer.
export function slowUpload(watch) {
  const half = Buffer.alloc(1000, 'a');
  const upload = request(`${watch.base}/api/files/content?path=/sd/slow.txt`,
    { method: 'PUT', headers: { cookie: watch.cookie(), 'content-length': 2000 } });
  const answered = new Promise((done, failed) => {
    upload.on('response', (answer) => { answer.resume(); done(answer.statusCode); });
    upload.on('error', failed);
  });
  upload.write(half);
  return { finish: () => { upload.end(half); return answered; } };
}
