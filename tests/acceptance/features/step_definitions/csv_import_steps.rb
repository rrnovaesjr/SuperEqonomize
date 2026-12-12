Given('Checking holds EUR 100.00 and I have a Transport category') do
  @application = DesktopApplication.new
  @application.start('Import.eqz', driver: true)
end

Given('a CSV statement with these contents:') do |contents|
  @statement = @application.write_statement(contents)
end

When('I import the statement as Transport expenses from Checking using ISO dates') do
  @application.choose_action('Import CSV File…')
  @application.wait_for_window('Import CSV file')
  @application.click('Next >')
  @application.type_text(@statement)
  @application.click('Next >')
  # The wizard maps columns 1–3 to date, description and cost.
  @application.click('Finish')
  @application.wait_for_window('Specify Format')
  @application.click('OK')
  @application.wait_for_window('Information')
  @application.click('OK')
  @application.wait_for_document
end

Then('the Expenses view shows exactly these imported expenses:') do |table|
  rows = @application.view_rows('Expenses', 'Cost')
  raise "Unexpected imports: #{rows.inspect}" unless rows.size == table.hashes.size

  table.hashes.each do |expected|
    row = rows.find { |item| item['Description'] == expected.fetch('Description') }
    unless row && row.values_at('Date', 'Category', 'From Account') == expected.values_at('Date', 'Category', 'Account')
      raise "Missing import #{expected.inspect}: #{rows.inspect}"
    end
    expect_amount(row.fetch('Cost'), expected.fetch('Amount'), expected.fetch('Description'))
  end
end
