import { json } from '@sveltejs/kit';
import type { RequestHandler } from './$types';
import mqtt from 'mqtt';

const MQTT_URL = process.env.MQTT_URL ?? 'mqtt://localhost:1883';

const globalForMqtt = globalThis as typeof globalThis & {
	__mqttClient?: mqtt.MqttClient;
};

const getMqttClient = (): Promise<mqtt.MqttClient> => {
	if (globalForMqtt.__mqttClient?.connected) {
		return Promise.resolve(globalForMqtt.__mqttClient);
	}

	return new Promise((resolve, reject) => {
		const client = globalForMqtt.__mqttClient ?? mqtt.connect(MQTT_URL);
		globalForMqtt.__mqttClient = client;

		const onConnect = () => {
			cleanup();
			resolve(client);
		};
		const onError = (err: Error) => {
			cleanup();
			reject(err);
		};
		const cleanup = () => {
			client.off('connect', onConnect);
			client.off('error', onError);
		};

		if (client.connected) {
			resolve(client);
			return;
		}

		client.once('connect', onConnect);
		client.once('error', onError);
	});
}

//Huge Security Issue Btw
//This is for test only
//So no auth(token needed for real project)
export const POST: RequestHandler = async ({ request }) => {

    const body = await request.json()

	const topic = "esp32c6/mini/cmd"

	const message = body.payload
    console.log(message)

	try {
		const client = await getMqttClient();

		await new Promise<void>((resolve, reject) => {
			client.publish(topic, message, { qos: 1 }, (err) => {
				if (err) reject(err);
				else resolve();
			});
		});

		return json({ ok: true, topic });
	} catch (err) {
		console.error('MQTT publish failed:', err);
		return json({ error: 'Failed to publish MQTT message' }, { status: 502 });
	}
};