Given('Checking holds EUR 100.00 and I have Groceries and Household categories') do
  @application = DesktopApplication.new
  @application.start('Split.eqz', driver: true)
end

When('I split a {string} payment from Checking into these expenses:') do |total, table|
  @items = table.hashes
  raise 'Split total mismatch' unless @items.sum { |item| monetary_amount(item.fetch('Amount')) } == monetary_amount(total)

  @application.press('Ctrl+w')
  @application.wait_for_window('New Split Transaction')
  @application.type_text('Shopping')
  @items.each do |item|
    @application.choose_action('New Expense…')
    @application.wait_for_window('Edit Expense')
    @application.type_text(item.fetch('Description'))
    @application.press('Tab')
    @application.press('Ctrl+a')
    @application.type_text(monetary_amount(item.fetch('Amount')).to_s('F'))
    2.times { @application.press('Tab') }
    @application.type_text(item.fetch('Category')[0])
    @application.click('OK')
    @application.wait_for_window('New Split Transaction')
  end
  @application.click('OK')
  @application.wait_for_document
end

Then('the Expenses view shows both split items with their categories and amounts') do
  rows = @application.view_rows('Expenses', 'Cost')
  raise "Unexpected split items: #{rows.inspect}" unless rows.size == @items.size

  @items.each do |item|
    # The Expenses view marks split items with a trailing asterisk.
    name = item.fetch('Description')
    row = rows.find { |expense| expense['Description'] == "#{name}*" }
    unless row && row.values_at('Category', 'From Account') == [item.fetch('Category'), 'Checking']
      raise "Missing split item #{name}: #{rows.inspect}"
    end
    expect_amount(row.fetch('Cost'), item.fetch('Amount'), name)
  end
end
