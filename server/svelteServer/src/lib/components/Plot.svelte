<script lang="ts">
  import "#lib/style/main.css";

  import uPlot from "uplot";
  import "uplot/dist/uPlot.min.css";

  const readThemeColors = () => {
    const styles = getComputedStyle(document.documentElement);
    return {
      axis: styles.getPropertyValue("--axis-stroke").trim(),
      grid:
        styles.getPropertyValue("--grid-stroke").trim()
    };
  };

  type Props = {
    label: string;
    unit: string;
    stroke: string;
    timestamps: number[];
    values: number[];
    height?: number;
  };

  let {
    label,
    unit,
    stroke,
    timestamps,
    values,
    height = 95,
  }: Props = $props();

  let container = $state<HTMLDivElement>();
  let chart: uPlot | null = null;

  $effect(() => {
    if (!container) return;

    const width = Math.max(220, container.clientWidth || 320);
    const {axis, grid} = readThemeColors()

    const opts: uPlot.Options = {
      width,
      height,
      scales: {
        x: { time: true },
      },
      axes: [
        { show: false },
        {
          size: 46,
          stroke: axis,
          grid: {
            stroke: grid,
            width: 1,
          },
        },
      ],
      series: [
        {},
        {
          label,
          stroke,
          width: 2,
          value: (_u, v) => (v == null ? "" : `${v.toFixed(1)} ${unit}`),
        },
      ],
    };


    const data: uPlot.AlignedData = [timestamps, values];
    chart = new uPlot(opts, data, container);

    const ro = new ResizeObserver((entries) => {
      const nextWidth = Math.floor(entries[0]?.contentRect.width ?? 0);
      if (nextWidth > 0 && chart) {
        chart.setSize({ width: nextWidth, height });
      }
    });
    ro.observe(container);

    return () => {
      ro.disconnect();
      chart?.destroy();
      chart = null;
    };
  });

  $effect(() => {
    if (!chart) return;
    chart.setData([timestamps, values]);
  });
</script>

<div class="mini-plot">
  <div class="mini-header">
    <span>{label}</span>
    <strong>{values.at(-1)?.toFixed(1) ?? "--"} {unit}</strong>
  </div>
  <div bind:this={container} class="canvas-wrap"></div>
</div>
