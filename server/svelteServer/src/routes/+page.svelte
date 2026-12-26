<script lang="ts">
  import "#lib/style/main.css";
  import { SvelteMap } from "svelte/reactivity";
  import type {
    Device,
    MqttRecivedData,
    RawDeviceData,
    RecivedData,
  } from "#lib/types/index.ts";
  import { onMount } from "svelte";

  let devices = $state(new SvelteMap<string, MqttRecivedData>());

  onMount(() => {
    const es = new EventSource("/api/stream");

    es.onmessage = (event) => {
      const dev: MqttRecivedData = JSON.parse(event.data);

	  devices.set(dev.topic, dev)
    };

    es.onerror = (err) => {
      console.error("Stream error:", err);
    };

    return () => es.close();
  });
</script>

<main class="page">
  <h1 class="title">MQTT Stream</h1>

  <ul>
    {#each devices as [id, mqttMessage] (id)}
      <li>
		{
			mqttMessage.recivedData.heatIndex
		}
      </li>
    {/each}
  </ul>
</main>
