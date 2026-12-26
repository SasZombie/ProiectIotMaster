import { mqttEvents, startMqtt } from '#lib/server/mqtt';
import type { RequestHandler } from './$types';

export const GET: RequestHandler = ({ request }) => {
	startMqtt();

	let cleanup = () => {};

	const stream = new ReadableStream({
		start(controller) {
			const encoder = new TextEncoder();
			let closed = false;

			const finish = () => {
				if (closed) return;
				closed = true;
				clearInterval(heartbeat);
				mqttEvents.off('message', onMessage);
				request.signal.removeEventListener('abort', finish);
				try {
					controller.close();
				} catch {
				}
			};

			cleanup = finish;

			const onMessage = (data: unknown) => {
				if (closed) return;
				try {
					controller.enqueue(encoder.encode(`data: ${JSON.stringify(data)}\n\n`));
				} catch {
					finish();
				}
			};

			const heartbeat = setInterval(() => {
				if (closed) return;
				try {
					controller.enqueue(encoder.encode(': ping\n\n'));
				} catch {
					finish();
				}
			}, 15000);

			mqttEvents.on('message', onMessage);
			request.signal.addEventListener('abort', finish, { once: true });
		},
		cancel() {
			cleanup();
		}
	});

	return new Response(stream, {
		headers: {
			'Content-Type': 'text/event-stream',
			'Cache-Control': 'no-cache, no-transform',
			Connection: 'keep-alive'
		}
	});
};