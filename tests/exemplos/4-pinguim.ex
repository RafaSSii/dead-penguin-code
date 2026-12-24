# Elixir usa o realce genérico do editor
defmodule Pinguim do
  def total(peixes), do: Enum.sum(peixes)

  def situacao(n) when n > 10, do: {:ok, "cheio"}
  def situacao(_), do: {:erro, "com fome"}
end

IO.puts(Pinguim.total([1, 2, 3]))
