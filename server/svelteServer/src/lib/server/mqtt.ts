import mqtt from "mqtt";
import { EventEmitter } from "node:events";
import type { RecivedData, Status } from "../types";

export const mqttEvents = new EventEmitter();

let started = false;

export const startMqtt = () => {
  const RawStatus = {
    Active: 0,
    Dead: 1,
    Warning: 2,
  } as const;

  const BYTE_TO_STATUS: Record<number, Status> = {
    [RawStatus.Active]: "ACTIVE",
    [RawStatus.Dead]: "DEAD",
    [RawStatus.Warning]: "WARNING",
  };

  const parseStatusByte = (byte: number): Status =>
    BYTE_TO_STATUS[byte] ?? "UNKNOWN";

  const parseRawBytes = (message: Uint8Array): RecivedData => {
    if (message.length < 5) {
      throw new RangeError(`Message format is invalid`);
    }

    let ind = 0;

    const data: RecivedData = {
      status: parseStatusByte(message[ind++]),
      temperatureC: message[ind++],
      humidity: message[ind++],
      heatIndex: message[ind++],
      numberOfMessages: message[ind++],
      messages: [],
    };

    for (let i = 0; i < data.numberOfMessages; i++) {
      const len = message[ind++] ?? 0;

      if (len > 0) {
        const end = ind + len;

        if (end > message.length)
          throw new RangeError(`Truncated message at index`);

        data.messages.push({
          messageLength: len,
          message: message.subarray(ind, end).toString(),
        });

        ind = end;
      }
    }

    return data;
  };

  if (started) return;
  started = true;

  const client = mqtt.connect(process.env.MQTT_URL || "mqtt://127.0.0.1:1883");

  client.on("connect", () => {
    console.log("SvelteKit server connected to Mosquitto");
    client.subscribe("esp32c6/#");
  });

  client.on("message", (topic, message, packet) => {

    console.log('MQTT recv:', {
		topic,
		retain: packet.retain,
		length: message.length,
		hex: Buffer.from(message).toString('hex')
	});
    // const data = {
    //   topic,
    //   payload: parseRawBytes(message),
    //   time: new Date().toISOString(),
    // };
    // mqttEvents.emit("message", data);
  });

  client.on("error", (err) => {
    console.error("MQTT client error:", err.message);
  });
};
