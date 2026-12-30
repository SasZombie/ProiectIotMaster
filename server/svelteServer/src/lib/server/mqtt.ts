import mqtt from "mqtt";
import { EventEmitter } from "node:events";
import type { Device, MqttRecivedData, RecivedData, Status } from "../types";

export const mqttEvents = new EventEmitter();

let started = false;

export const startMqtt = () => {

  const DeadDevice: RecivedData = 
  {
    status: "DEAD",
    temperatureC: 0,
    heatIndex: 0,
    humidity: 0,
    numberOfMessages: 0,
    messages: []
  }
  const RawStatus = {
    Ok: 0,
    Warning: 1,
    Fail: 2,
  } as const;

  const BYTE_TO_STATUS: Record<number, Status> = {
    [RawStatus.Ok]: "OK",
    [RawStatus.Warning]: "WARNING",
    [RawStatus.Fail]: "DEAD",
  };

  const parseStatusByte = (byte: number): Status =>
    BYTE_TO_STATUS[byte] ?? "UNKNOWN";

  const parseRawBytes = (message: Buffer<ArrayBufferLike>): RecivedData => {
    
    //status + 2 * temp + 2 * hum + 2 * heat + nrMessages is the minimum payload
    // 8 bytes
    if (message.length < 1 + 2 + 2 + 2 + 1) {
      throw new RangeError(`Message format is invalid`);
    }

    let ind = 0;

    const data: RecivedData = {
      status: parseStatusByte(message[ind++]),
      temperatureC: 0,
      humidity: 0,
      heatIndex: 0,
      numberOfMessages: 0,
      messages: [],
    };

    data.temperatureC = message.readInt16BE(ind) / 100;
    ind = ind + 2
    
    data.humidity = message.readInt16BE(ind) / 100;
    ind = ind + 2
    
    data.heatIndex = message.readInt16BE(ind) / 100;
    ind = ind + 2

    data.numberOfMessages = message[ind++]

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
    const topicParts = topic.split("/")
    const topicName = topicParts.at(topicParts.length - 1)

    switch (topicName) {
      case "status":
        console.log("Status message sent! Maybe I do smth with this?");

        if(message.toString() === "offline")
        {
           const data: Device = {
            identifier: topicParts[0],
            recivedData: {
              topic: topic,
              mqttData: DeadDevice,
              date: new Date(),
            }
          };
          mqttEvents.emit("message", data);
        }
        break;
        
        case "state":
          
          const data: Device = {
            identifier: topicParts[0],
            recivedData: {
              topic: topic,
              mqttData: parseRawBytes(message),
              date: new Date(),
            }
          };
          mqttEvents.emit("message", data);
        break;

      default:
        console.log("Unhandled topic = ", topicName);
        break;
    }
  });

  client.on("error", (err) => {
    console.error("MQTT client error:", err.message);
  });
};
