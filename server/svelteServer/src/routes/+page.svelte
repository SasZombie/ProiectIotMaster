<script lang="ts">
  import "#lib/style/main.css";
  import { SvelteMap } from "svelte/reactivity";
  import type { Device, Status } from "#lib/types/index.ts";
  import { onMount } from "svelte";
  import Plot from "#lib/components/Plot.svelte";

  const toUnixSeconds = (d: Date | string | number): number => {
    if (d instanceof Date) return d.getTime() / 1000;
    if (typeof d === "string") return new Date(d).getTime() / 1000;
    return d > 1e12 ? d / 1000 : d;
  };

  //If this should store 1k+ elements, this should
  //Probablly be transfored in a ring buffer
  //Rather than this simple implementation
  class HistroyBuffer {
    private items = $state<number[]>([]);
    private max: number;

    constructor(newMax: number = 50) {
      this.max = newMax;
    }

    push(value: number): void {
      const next =
        this.items.length >= this.max
          ? [...this.items.slice(-(this.max - 1)), value]
          : [...this.items, value];
      this.items = next;
    }

    get all(): number[] {
      return this.items;
    }

    get latest(): number | undefined {
      return this.items.at(-1);
    }
  }

  interface Card {
    cardOpen: boolean;
    status: Status,
    identifier: string;
    unixSeccondsHistory: HistroyBuffer;
    pastTemp: HistroyBuffer;
    pastHumidity: HistroyBuffer;
    pastHeatIndex: HistroyBuffer;
  }

  let cards = $state(new SvelteMap<string, Card>());

  onMount(() => {
    const es = new EventSource("/api/stream");

    es.onmessage = (event) => {
      const dev: Device = JSON.parse(event.data);

      let currentCard = cards.get(dev.identifier);

      if (!currentCard) {
        currentCard = {
          cardOpen: false,
          status: 'UNKNOWN',
          identifier: dev.identifier,
          unixSeccondsHistory: new HistroyBuffer(50),
          pastTemp: new HistroyBuffer(50),
          pastHumidity: new HistroyBuffer(50),
          pastHeatIndex: new HistroyBuffer(50),
        };
        cards.set(dev.identifier, currentCard);
      }

      currentCard.status = dev.recivedData.mqttData.status
      currentCard.unixSeccondsHistory.push(toUnixSeconds(dev.recivedData.date));
      currentCard.pastHeatIndex.push(dev.recivedData.mqttData.heatIndex);
      currentCard.pastHumidity.push(dev.recivedData.mqttData.humidity);
      currentCard.pastTemp.push(dev.recivedData.mqttData.temperatureC);
    };

    es.onerror = (err) => {
      console.error("Stream error:", err);
    };

    return () => es.close();
  });

  const toggleDropDown = (id: string) => {
    const currentCard = cards.get(id);

    if (currentCard === undefined) {
      console.log(
        "Tried to toggle a button that doesnt exist. How did this happen?",
      );
      return;
    }
    console.log("Toggling");
    cards.set(id, {
      ...currentCard,
      cardOpen: !currentCard.cardOpen,
    });
  };

  let counter = 1;
  const duplicate = () => {
    cards.forEach((c) => cards.set(c.identifier + counter, c));
    counter = counter + 1;
  };
</script>

<main class="page">
  <h1 class="title">MQTT Devices</h1>

  <button
    onclick={() => {
      duplicate();
    }}
  >
    Clone elemnts
  </button>
  <ul class="device-list">
    {#each cards as [id, card] (id)}
      <li class="device-item">
        <button
          type="button"
          class="device-btn"
          onclick={() => toggleDropDown(id)}
        >
          <span class="device-id" data-status={card.status}>
            {card.identifier}
          </span>

          <span class="device-chevron">{card.cardOpen ? "-" : "+"}</span>
        </button>

        {#if card.cardOpen}
          {const ts = $derived(card.unixSeccondsHistory.all)}
          <div class="plots">
            <Plot
              label="Temperature"
              unit="°C"
              stroke="#e11d48"
              timestamps={ts}
              values={card.pastTemp.all}
            />
            <Plot
              label="Humidity"
              unit="%"
              stroke="#0284c7"
              timestamps={ts}
              values={card.pastHumidity.all}
            />
            <Plot
              label="Heat Index"
              unit="°C"
              stroke="#d97706"
              timestamps={ts}
              values={card.pastHeatIndex.all}
            />
          </div>
        {/if}
      </li>
    {/each}
  </ul>
</main>
