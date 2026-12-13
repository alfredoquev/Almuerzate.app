import { test, expect } from '@playwright/test';

test('test', async ({ page }) => {
  await page.goto('http://34.68.135.148:6767/');
  await page.getByRole('textbox', { name: 'Usuario' }).click();
  await page.getByRole('textbox', { name: 'Usuario' }).fill('estudiante11');
  await page.getByRole('textbox', { name: 'Contraseña' }).click();
  await page.getByRole('textbox', { name: 'Contraseña' }).fill('passkey_prueba_11');
  await page.getByRole('button', { name: 'Ingresar' }).click();

  await expect(page.locator('#weekly-schedule')).toBeVisible();

  await expect(page.locator('#weekly-schedule')).toContainText('Lunes');
  await expect(page.locator('#weekly-schedule')).toContainText('Martes');
  await expect(page.locator('#weekly-schedule')).toContainText('Miércoles');
  await expect(page.locator('#weekly-schedule')).toContainText('Jueves');
  await expect(page.locator('#weekly-schedule')).toContainText('Viernes');
});