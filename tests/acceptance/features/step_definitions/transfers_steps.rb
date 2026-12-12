Given('the household budget is open with EUR 250.00 in Checking and EUR 75.00 in Savings') do
  @application = DesktopApplication.new
  @application.start('Household.eqz', driver: true)
end

When('I move EUR 50.00 to savings') do
  @application.press('Ctrl+t')
  @application.wait_for_window('New Transfer')
  @application.type_text('Transfer')
  @application.press('Tab')
  @application.press('Ctrl+a')
  @application.type_text('50.00')
  # Skip the three date sections and the default source account.
  5.times { @application.press('Tab') }
  @application.press('Down')
  @application.click('OK')
  @application.wait_for_document
end

Then('the Transfers view shows one transfer of {string} from {string} to {string}') do |amount, from, to|
  rows = @application.view_rows('Transfers', 'Amount')
  unless rows.size == 1 && rows.first.values_at('From', 'To') == [from, to]
    raise "Unexpected transfers: #{rows.inspect}"
  end
  expect_amount(rows.first.fetch('Amount'), amount, 'Transfer')
end
