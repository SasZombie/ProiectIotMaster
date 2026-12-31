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

  type Theme = "dark" | "light";
  let theme = $state<Theme>("dark");

  const applyTheme = (next: Theme) => {
    theme = next;
    document.documentElement.dataset.theme = next;

    localStorage.setItem("theme", next);
  };

  const toggleTheme = () => {
    applyTheme(theme === "dark" ? "light" : "dark");
  };

  //If this should store 1k+ elements, this should
  //Probablly be transfored in a ring buffer
  //Rather than this simple implementation
  class HistroyBuffer<T> {
    private items = $state<T[]>([]);
    private max: number;

    constructor(newMax: number = 50) {
      this.max = newMax;
    }

    push(value: T): void {
      const next =
        this.items.length >= this.max
          ? [...this.items.slice(-(this.max - 1)), value]
          : [...this.items, value];
      this.items = next;
    }

    get all(): T[] {
      return this.items;
    }

    get latest(): T | undefined {
      return this.items.at(-1);
    }
  }

  class CardState {
    cardOpen = $state(false);
    status = $state<Status>("UNKNOWN");
    identifier: string;
    unixSeccondsHistory = new HistroyBuffer<number>(50);
    pastTemp = new HistroyBuffer<number>(50);
    pastHumidity = new HistroyBuffer<number>(50);
    pastHeatIndex = new HistroyBuffer<number>(50);
    pastMessages = new HistroyBuffer<string>(50);

    constructor(identifier: string) {
      this.identifier = identifier;
    }
  }

  const cards = new SvelteMap<string, CardState>();

  onMount(() => {
    const es = new EventSource("/api/stream");
    const saved = localStorage.getItem("theme");
    if (saved === "light" || saved === "dark") {
      applyTheme(saved);
    }

    es.onmessage = (event) => {
      const dev: Device = JSON.parse(event.data);

      let currentCard = cards.get(dev.identifier);

      if (!currentCard) {
        currentCard = new CardState(dev.identifier);
        cards.set(dev.identifier, currentCard);
      }

      currentCard.status = dev.recivedData.mqttData.status;
      console.log(currentCard.status);
      currentCard.unixSeccondsHistory.push(toUnixSeconds(dev.recivedData.date));
      currentCard.pastHeatIndex.push(dev.recivedData.mqttData.heatIndex);
      currentCard.pastHumidity.push(dev.recivedData.mqttData.humidity);
      currentCard.pastTemp.push(dev.recivedData.mqttData.temperatureC);
      for (const recivedMsg of dev.recivedData.mqttData.messages) {
        currentCard.pastMessages.push(recivedMsg.message);
      }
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

    currentCard.cardOpen = !currentCard.cardOpen;
  };

  let counter = 1;
  const duplicate = () => {
    cards.forEach((c) => {
      cards.set(c.identifier + counter, c);
    });
    counter = counter + 1;
  };

  let realData = false;

  type SendCommandResult =
    | { ok: true; topic: string }
    | { ok: false; error: string };

  const sendEspCommand = async (
    identifier: string,
  ): Promise<SendCommandResult> => {
    realData = !realData;
    const payload = realData ? "0" : "1";

    const res = await fetch("/api/command", {
      method: "POST",
      headers: { "Content-Type": "application/json" },
      body: JSON.stringify({ identifier, payload }),
    });

    const data = await res.json().catch(() => ({}));

    if (!res.ok) {
      return {
        ok: false,
        error:
          typeof data.error === "string" ? data.error : `HTTP ${res.status}`,
      };
    }

    return { ok: true, topic: data.topic };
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

  <button
    onclick={() => {
      sendEspCommand("esp32c6");
    }}
  >
    Toggle Data Type
  </button>
  <button type="button" class="theme-toggle" onclick={toggleTheme}>
    {theme === "dark" ? "Light theme" : "Dark theme"}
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
          {const msgLen = $derived(card.pastMessages.all.length)}
          <div class="card-body">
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

            <aside class="message-feed" aria-label="Incoming MQTT messages">
              <div class="message-feed__header">
                <span>Messages</span>
                <span class="message-feed__count">{msgLen}</span>
              </div>

              {#if msgLen === 0}
                <p class="message-feed__empty">Waiting for payloads...</p>
              {:else}
                <ul class="message-feed__list">
                  {#each card.pastMessages.all as msg}
                    <li class="message-item">
                      <div class="message-item__meta"></div>
                      <pre class="message-item__raw">{new Date()} {msg}</pre>
                    </li>
                  {/each}
                </ul>
              {/if}
            </aside>
          </div>
        {/if}
      </li>
    {/each}
  </ul>
</main>
