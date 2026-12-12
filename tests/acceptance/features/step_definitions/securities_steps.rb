module SecuritiesSteps
  def holding(name, shares)
    rows = @application.view_rows('Securities', 'Shares').select { |row| row['Name'] == name }
    unless rows.size == 1 && BigDecimal(rows.first.fetch('Shares')) == shares
      raise "Expected #{shares} shares of #{name}, got #{rows.inspect}"
    end
    rows.first
  end
end

World(SecuritiesSteps)

Given('I hold {int} shares of {string} with a latest quote of {string}') do |shares, name, quote|
  @application = DesktopApplication.new
  @application.start('Holding.eqz', driver: true)
  expect_amount(holding(name, shares).fetch('Quote'), quote, 'Previous quote')
end

When("I enter today's quote of {string} per share for {string}") do |quote, name|
  @application.click("row:#{name}")
  @application.click('Set Quote…')
  @application.wait_for_window("Set Quote (#{name})")
  @application.press('Ctrl+a')
  @application.type_text(monetary_amount(quote).to_s('F'))
  @application.click('OK')
  @application.wait_for_document
  @new_quote = quote
end

Then('the Securities view shows {int} shares of {string} worth {string}') do |shares, name, value|
  row = holding(name, shares)
  expect_amount(row.fetch('Quote'), @new_quote, 'Updated quote')
  expect_amount(row.fetch('Value'), value, 'Holding value')
end
